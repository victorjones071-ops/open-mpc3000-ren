// C:\OpenMPC3000\src\seq.cpp
#include "seq.h"
#include <algorithm>
#include <cmath>

std::mutex g_seq_mutex;
std::vector<SeqEvent> g_sequences[NUM_SEQS];
std::vector<AutoEvent> g_auto_sequences[NUM_SEQS];

void record_auto_event(int pad, uint8_t param, int value) {
    if (!g_playing.load() || (!g_recording.load() && !g_overdub.load() && !g_qlink_auto.load())) return;
    int tick = ((g_current_tick.load() % TICKS_PER_LOOP) + TICKS_PER_LOOP) % TICKS_PER_LOOP;
    int seq_idx = g_cur_seq.load();
    std::lock_guard<std::mutex> lock(g_seq_mutex);
    auto& aseq = g_auto_sequences[seq_idx];
    for (auto it = aseq.begin(); it != aseq.end(); ) {
        if (it->pad == pad && it->param == param && std::abs(it->tick - tick) <= 2) {
            it = aseq.erase(it);
        } else {
            ++it;
        }
    }
    aseq.push_back({ tick, pad, param, static_cast<int16_t>(value) });
}

void clear_pad_automation(int pad) {
    int seq_idx = g_cur_seq.load();
    std::lock_guard<std::mutex> lock(g_seq_mutex);
    auto& aseq = g_auto_sequences[seq_idx];
    aseq.erase(std::remove_if(aseq.begin(), aseq.end(), [pad](const AutoEvent& e) {
        return e.pad == pad;
    }), aseq.end());
}
std::atomic<int>  g_cur_seq(0);
std::atomic<bool> g_song_mode(false);
std::atomic<bool> g_note_repeat(false);
std::atomic<bool> g_playing(false);
std::atomic<bool> g_recording(true);
std::atomic<bool> g_overdub(false);
std::atomic<bool> g_qlink_auto(false);
std::atomic<bool> g_metronome(true);
std::atomic<bool> g_step_mode(false);
std::atomic<int>  g_step_bar(0);
std::atomic<int>  g_last_step(0);
std::atomic<int>  g_pad_loop_steps[NUM_PADS];
std::atomic<bool> g_pad_muted[NUM_PADS];
static struct PolyInit {
    PolyInit() {
        for (int i = 0; i < NUM_PADS; ++i) { g_pad_loop_steps[i] = 16; g_pad_muted[i] = false; }
    }
} s_poly_init;

void set_pad_loop_steps(int pad, int steps) {
    if (pad < 0 || pad >= NUM_PADS) return;
    int clamped = std::clamp(steps, 1, MAX_PAD_STEPS);
    g_pad_loop_steps[pad] = clamped;
    if (g_last_step.load() >= clamped) g_last_step = clamped - 1;
    g_step_bar = g_last_step.load() / 16;
}
std::atomic<int>  g_bpm(94);
std::atomic<int>  g_current_tick(0);
std::atomic<int>  g_current_bank(0);
std::atomic<int>  g_tc_index(3);
std::atomic<int>  g_swing(54);
std::atomic<int>  g_last_pad(0);
std::atomic<int>  g_pad_flash[PADS_PER_BANK];
std::atomic<uint8_t> g_pad_held_vel[PADS_PER_BANK];
std::atomic<bool> g_running(true);

void switch_sequence(int next_seq) {
    if (next_seq < 0 || next_seq >= NUM_SEQS) return;
    g_cur_seq = next_seq;
}

int quantize_tick(int raw_tick) {
    int div = TC_DIVISIONS[g_tc_index.load()];
    if (div <= 0) return ((raw_tick % TICKS_PER_LOOP) + TICKS_PER_LOOP) % TICKS_PER_LOOP;
    int step = (raw_tick + div / 2) / div;
    int q_tick = step * div;
    return ((q_tick % TICKS_PER_LOOP) + TICKS_PER_LOOP) % TICKS_PER_LOOP;
}

int step_to_tick(int bar_idx, int step_0_to_15) {
    int q_tick = (bar_idx * 16 + step_0_to_15) * 24;
    return ((q_tick % TICKS_PER_LOOP) + TICKS_PER_LOOP) % TICKS_PER_LOOP;
}

int apply_live_swing(int base_tick) {
    int t = ((base_tick % TICKS_PER_LOOP) + TICKS_PER_LOOP) % TICKS_PER_LOOP;
    int swing_pct = std::clamp(g_swing.load(), 50, 75);
    if (swing_pct <= 50) return t;
    // MPC3000 16th-note swing: each 8th-note pair = 48 ticks (downbeat at 0, offbeat 16th at 24..36)
    int pair_base = (t / 48) * 48;
    int rem = t - pair_base;
    if (rem >= 20 && rem <= 36) {
        int delay = static_cast<int>(std::lround(((swing_pct - 50) * 48.0) / 100.0));
        t = (pair_base + 24 + delay) % TICKS_PER_LOOP;
    }
    return t;
}

bool has_step_event(int pad, int bar_idx, int step_0_to_15) {
    int start_tick = (bar_idx * 16 + step_0_to_15) * 24;
    int end_tick   = start_tick + 24;
    std::lock_guard<std::mutex> lock(g_seq_mutex);
    for (const auto& ev : g_sequences[g_cur_seq.load()]) {
        if (ev.pad == pad && ev.tick >= start_tick && ev.tick < end_tick) return true;
    }
    return false;
}

uint8_t get_step_velocity(int pad, int bar_idx, int step_0_to_15) {
    int start_tick = (bar_idx * 16 + step_0_to_15) * 24;
    int end_tick   = start_tick + 24;
    std::lock_guard<std::mutex> lock(g_seq_mutex);
    for (const auto& ev : g_sequences[g_cur_seq.load()]) {
        if (ev.pad == pad && ev.tick >= start_tick && ev.tick < end_tick) return ev.velocity;
    }
    return 0;
}

void adjust_step_velocity(int pad, int bar_idx, int step_0_to_15, int delta) {
    int start_tick = (bar_idx * 16 + step_0_to_15) * 24;
    int end_tick   = start_tick + 24;
    std::lock_guard<std::mutex> lock(g_seq_mutex);
    for (auto& ev : g_sequences[g_cur_seq.load()]) {
        if (ev.pad == pad && ev.tick >= start_tick && ev.tick < end_tick) {
            int nv = std::clamp(static_cast<int>(ev.velocity) + delta, 15, 127);
            ev.velocity = static_cast<uint8_t>(nv);
        }
    }
}

void apply_16_level_ramp(int pad, int bar_idx) {
    std::lock_guard<std::mutex> lock(g_seq_mutex);
    for (int s = 0; s < 16; ++s) {
        int start_tick = (bar_idx * 16 + s) * 24;
        int end_tick   = start_tick + 24;
        uint8_t target_vel = static_cast<uint8_t>(15 + (s * 112) / 15);
        for (auto& ev : g_sequences[g_cur_seq.load()]) {
            if (ev.pad == pad && ev.tick >= start_tick && ev.tick < end_tick) {
                ev.velocity = target_vel;
            }
        }
    }
}

void toggle_step_event(int pad, int bar_idx, int step_0_to_15, uint8_t velocity) {
    int abs_step = bar_idx * 16 + step_0_to_15;
    g_last_step = abs_step;
    if (pad >= 0 && pad < NUM_PADS && abs_step >= g_pad_loop_steps[pad].load()) {
        g_pad_loop_steps[pad] = std::clamp(abs_step + 1, 1, MAX_PAD_STEPS);
    }
    int start_tick = (bar_idx * 16 + step_0_to_15) * 24;
    int end_tick   = start_tick + 24;
    std::lock_guard<std::mutex> lock(g_seq_mutex);
    auto& seq = g_sequences[g_cur_seq.load()];
    bool removed = false;
    for (auto it = seq.begin(); it != seq.end(); ) {
        if (it->pad == pad && it->tick >= start_tick && it->tick < end_tick) {
            it = seq.erase(it);
            removed = true;
        } else {
            ++it;
        }
    }
    if (!removed) {
        seq.push_back({ step_to_tick(bar_idx, step_0_to_15), pad, velocity });
    }
}
 