extern bool g_bridge_mode;
// C:\OpenMPC3000\src\usb_hw.cpp
#include "usb_hw.h"
#include "config.h"
#include "audio.h"
#include "lcd_ui.h"
#include "midi_out.h"
#include "sampler.h"

#include <libusb.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <thread>

std::mutex g_hw_mutex;
static std::mutex g_usb_tx_mutex;
static libusb_device_handle* g_usb_handle = nullptr;

void usb_hw_send_midi(uint8_t cable, uint8_t status, uint8_t d1, uint8_t d2) {
    std::lock_guard<std::mutex> lk(g_usb_tx_mutex);
    if (!g_usb_handle) return;
    uint8_t cin = (status >= 0xF0) ? 0x0F : ((status >> 4) & 0x0F);
    uint8_t pkt[4] = { static_cast<uint8_t>(((cable & 0x0F) << 4) | cin), status, d1, d2 };
    int act = 0;
    libusb_bulk_transfer(g_usb_handle, HwConfig::USB_EP_LCD_OUT, pkt, 4, &act, 5);
}
std::string g_hw_status = "HW: SEARCHING...";
std::string g_last_event_hex = "NONE";
std::atomic<int> g_cursor_field(0);
std::atomic<bool> g_trim_view(false);
std::atomic<bool> g_browser_view(false);
std::atomic<bool> g_naming_view(false);
std::atomic<int> g_naming_target(0);
std::atomic<int> g_naming_pos(0);
char g_naming_buf[13] = "MPC_01      ";

static const char NAMING_CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_- ";

static void save_pad_slice_named(int ap, const std::string& custom_name) {
    std::vector<float> slice;
    {
        std::lock_guard<std::mutex> lk(g_audio_mutex);
        const auto& smp = g_pads[ap].samples;
        if (smp.empty()) return;
        size_t s0 = (size_t(std::clamp(g_pads[ap].start_pct, 0, 99)) * smp.size()) / 100;
        size_t s1 = (size_t(std::clamp(g_pads[ap].end_pct, 1, 100)) * smp.size()) / 100;
        if (s1 <= s0 + 8) return;
        slice.assign(smp.begin() + s0, smp.begin() + s1);
        g_pads[ap].name = custom_name.substr(0, 10);
    }
    std::error_code ec;
    std::filesystem::create_directories("samples", ec);
    std::string path = "samples/" + custom_name + ".wav";
    std::ofstream f(path, std::ios::binary);
    if (!f) { set_hw_status("SAVE FAILED"); return; }

    uint32_t ns = static_cast<uint32_t>(slice.size()), dsz = ns * 2, rsz = 36 + dsz, sr = SAMPLE_RATE, br = sr * 2, fsz = 16;
    uint16_t fmt = 1, ch = 1, ba = 2, bits = 16;
    f.write("RIFF", 4); f.write((char*)&rsz, 4); f.write("WAVEfmt ", 8); f.write((char*)&fsz, 4);
    f.write((char*)&fmt, 2); f.write((char*)&ch, 2); f.write((char*)&sr, 4); f.write((char*)&br, 4);
    f.write((char*)&ba, 2); f.write((char*)&bits, 2); f.write("data", 4); f.write((char*)&dsz, 4);
    std::vector<int16_t> pcm(ns);
    for (uint32_t i = 0; i < ns; ++i) pcm[i] = int16_t(std::clamp(slice[i], -1.0f, 1.0f) * 32767.0f);
    f.write((char*)pcm.data(), dsz);
    set_hw_status("SAVED: " + path);
}

void naming_open(int target_type, const std::string& initial_name) {
    {
        std::lock_guard<std::mutex> lk(g_hw_mutex);
        g_naming_target = target_type;
        g_naming_pos = 0;
        for (int i = 0; i < 12; ++i) g_naming_buf[i] = ' ';
        g_naming_buf[12] = '\0';
        for (size_t i = 0; i < initial_name.size() && i < 12; ++i) {
            char c = char(std::toupper(static_cast<unsigned char>(initial_name[i])));
            bool ok = false;
            for (size_t k = 0; k < sizeof(NAMING_CHARS) - 1; ++k) if (NAMING_CHARS[k] == c) ok = true;
            g_naming_buf[i] = ok ? c : '_';
        }
        g_naming_view = true;
    }
    set_hw_status("NAME: [WHEEL] CHAR  [CUR] POS  [ENT] SAVE");
}

void naming_scroll_char(int delta) {
    std::lock_guard<std::mutex> lk(g_hw_mutex);
    int pos = std::clamp(g_naming_pos.load(), 0, 11);
    int nchars = int(sizeof(NAMING_CHARS) - 1);
    int idx = 0;
    for (int i = 0; i < nchars; ++i) if (NAMING_CHARS[i] == g_naming_buf[pos]) { idx = i; break; }
    idx = (idx + (delta % nchars) + nchars) % nchars;
    g_naming_buf[pos] = NAMING_CHARS[idx];
}

void naming_move_pos(int delta) {
    int cur = g_naming_pos.load();
    g_naming_pos = (cur + (delta % 12) + 12) % 12;
}

static void browser_scan_dir();
void naming_confirm() {
    std::string clean;
    {
        std::lock_guard<std::mutex> lk(g_hw_mutex);
        clean = std::string(g_naming_buf, 12);
    }
    while (!clean.empty() && clean.back() == ' ') clean.pop_back();
    if (clean.empty()) clean = "UNTITLED";
    for (char& c : clean) if (c == ' ') c = '_';

    int tgt = g_naming_target.load();
    g_naming_view = false;
    if (tgt == 0) {
        save_pad_slice_named(std::clamp(g_last_pad.load(), 0, NUM_PADS - 1), clean);
    } else if (tgt == 1) {
        save_named_kit(clean);
        if (g_browser_view.load()) browser_scan_dir();
    } else if (tgt == 2) {
        save_named_beat(clean);
        if (g_browser_view.load()) browser_scan_dir();
    }
}
std::atomic<int> g_browser_idx(0);
std::string g_browser_dir = ".";
std::vector<std::string> g_browser_items;

static void browser_scan_dir() {
    std::lock_guard<std::mutex> lk(g_hw_mutex);
    g_browser_items.clear();
    g_browser_items.push_back("..");
    std::error_code ec;
    std::vector<std::string> dirs, files;
    for (const auto& entry : std::filesystem::directory_iterator(g_browser_dir, ec)) {
        std::string fn = entry.path().filename().string();
        if (fn.empty() || fn[0] == '.') continue;
        if (entry.is_directory(ec)) dirs.push_back("[DIR] " + fn);
        else {
            std::string ext = entry.path().extension().string();
            for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (ext == ".wav" || ext == ".mpc3") files.push_back(fn);
        }
    }
    std::sort(dirs.begin(), dirs.end());
    std::sort(files.begin(), files.end());
    g_browser_items.insert(g_browser_items.end(), dirs.begin(), dirs.end());
    g_browser_items.insert(g_browser_items.end(), files.begin(), files.end());
    int sz = int(g_browser_items.size());
    if (g_browser_idx.load() >= sz) g_browser_idx = std::max(0, sz - 1);
}

void browser_toggle() {
    bool nxt = !g_browser_view.load();
    if (nxt) {
        std::error_code ec;
        std::filesystem::create_directories("samples", ec);
        auto root = std::filesystem::weakly_canonical("samples", ec);
        auto cur  = std::filesystem::weakly_canonical(g_browser_dir, ec);
        if (ec || cur.string().rfind(root.string(), 0) != 0) g_browser_dir = root.string();
        browser_scan_dir();
        g_trim_view = false; g_step_mode = false; g_sampler_view = false; g_midi_menu = false;
        g_browser_view = true;
        set_hw_status("BROWSE: [ENT] LOAD | [F1] SV KIT | [F2] SV BEAT");
    } else {
        g_browser_view = false;
        set_hw_status("MAIN SCREEN");
    }
}

void browser_scroll(int delta) {
    int sz = 0;
    { std::lock_guard<std::mutex> lk(g_hw_mutex); sz = int(g_browser_items.size()); }
    if (sz <= 0) return;
    int cur = g_browser_idx.load();
    g_browser_idx = (cur + delta % sz + sz) % sz;
}

void browser_up_dir() {
    std::error_code ec;
    auto root = std::filesystem::weakly_canonical("samples", ec);
    auto cur  = std::filesystem::weakly_canonical(g_browser_dir, ec);
    if (!ec && cur != root && cur.string().rfind(root.string(), 0) == 0 && cur.has_parent_path()) {
        g_browser_dir = cur.parent_path().string();
    } else {
        g_browser_dir = root.string();
    }
    g_browser_idx = 0;
    browser_scan_dir();
}

void browser_enter(bool close_after) {
    std::string sel;
    {
        std::lock_guard<std::mutex> lk(g_hw_mutex);
        int idx = g_browser_idx.load();
        if (idx < 0 || idx >= int(g_browser_items.size())) return;
        sel = g_browser_items[idx];
    }
    if (sel == "..") { browser_up_dir(); return; }
    if (sel.rfind("[DIR] ", 0) == 0) {
        std::filesystem::path next_p = std::filesystem::path(g_browser_dir) / sel.substr(6);
        g_browser_dir = next_p.string();
        g_browser_idx = 0;
        browser_scan_dir();
        return;
    }
    std::filesystem::path full_p = std::filesystem::path(g_browser_dir) / sel;
    std::string ext = full_p.extension().string();
    for (char& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
    if (ext == ".mpc3") {
        if (load_mpc3_path(full_p.string())) {
            if (close_after) g_browser_view = false;
        } else {
            set_hw_status("MPC3 LOAD FAILED: " + sel);
        }
        return;
    }
    int pad = std::clamp(g_last_pad.load(), 0, NUM_PADS - 1);
    if (load_wav_16bit(full_p, g_pads[pad], pad)) {
        trigger_pad_custom(pad, 115, 0, false, false, true);
        if (close_after) {
            g_browser_view = false;
            set_hw_status("LOADED: " + sel);
        } else {
            set_hw_status("PREVIEW: " + sel);
        }
    } else {
        set_hw_status("LOAD FAILED: " + sel);
    }
}
std::atomic<int> g_trim_field(0);
std::atomic<int> g_trim_zoom(1);
std::atomic<int> g_chop_slices(16);

void trim_editor_chop(int src_pad, int target_bank, int slices) {
    if (slices == 16) { auto_chop_pad_to_bank(src_pad, target_bank); return; }
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    const auto& src = g_pads[src_pad].samples;
    if (src.empty()) return;
    size_t i0 = (size_t(std::clamp(g_pads[src_pad].start_pct, 0, 99)) * src.size()) / 100;
    size_t i1 = (size_t(std::clamp(g_pads[src_pad].end_pct, 1, 100)) * src.size()) / 100;
    if (i1 <= i0 + 16) return;
    size_t span = i1 - i0;
    int count = std::clamp(slices, 2, 16);
    for (int st = 0; st < count; ++st) {
        int dst = (target_bank * 16) + st;
        if (dst >= NUM_PADS) break;
        kill_voices_for_pad(dst);
        size_t s0 = i0 + (size_t(st) * span) / size_t(count);
        size_t s1 = i0 + (size_t(st + 1) * span) / size_t(count);
        g_pads[dst].samples.assign(src.begin() + s0, src.begin() + s1);
        g_pads[dst].name = g_pads[src_pad].name + "_" + std::to_string(st + 1);
        g_pads[dst].start_pct = 0; g_pads[dst].end_pct = 100;
        g_pads[dst].volume_pct = 100; g_pads[dst].pan = 0;
        g_pads[dst].tune_semitones = 0; g_pads[dst].decay_pct = 100;
        g_pads[dst].cutoff_pct = 100; g_pads[dst].reso_pct = 0;
        g_pads[dst].mute_group = 0; g_pads[dst].reverse = false;
    }
}

void trim_editor_adjust(int delta) {
    int ap = std::clamp(g_last_pad.load(), 0, NUM_PADS - 1);
    int fld = g_trim_field.load();
    bool audition = false;
    if (fld == 0) {
        std::lock_guard<std::mutex> lk(g_audio_mutex);
        g_pads[ap].start_pct = std::clamp(g_pads[ap].start_pct + delta, 0, std::max(0, g_pads[ap].end_pct - 1));
        audition = true;
    } else if (fld == 1) {
        std::lock_guard<std::mutex> lk(g_audio_mutex);
        g_pads[ap].end_pct = std::clamp(g_pads[ap].end_pct + delta, std::min(100, g_pads[ap].start_pct + 1), 100);
        audition = true;
    } else if (fld == 2) {
        const int zvals[4] = { 1, 2, 4, 8 };
        int cur = g_trim_zoom.load(), idx = 0;
        for (int i = 0; i < 4; ++i) if (zvals[i] == cur) idx = i;
        g_trim_zoom = zvals[std::clamp(idx + (delta > 0 ? 1 : -1), 0, 3)];
    } else if (fld == 3) {
        toggle_pad_reverse(ap);
        audition = true;
    } else if (fld == 4) {
        std::lock_guard<std::mutex> lk(g_audio_mutex);
        auto& smp = g_pads[ap].samples;
        if (!smp.empty()) {
            size_t i0 = (size_t(g_pads[ap].start_pct) * smp.size()) / 100;
            size_t i1 = (size_t(g_pads[ap].end_pct) * smp.size()) / 100;
            float pk = 0.0f;
            for (size_t i = i0; i < i1; ++i) pk = std::max(pk, std::abs(smp[i]));
            if (pk > 0.0001f) {
                float gain = 0.98f / pk;
                for (size_t i = 0; i < smp.size(); ++i) smp[i] = std::clamp(smp[i] * gain, -1.0f, 1.0f);
                set_hw_status("NORMALIZED TO 0dB");
                audition = true;
            }
        }
    } else if (fld == 5) {
        std::lock_guard<std::mutex> lk(g_audio_mutex);
        auto& smp = g_pads[ap].samples;
        if (!smp.empty() && (g_pads[ap].start_pct > 0 || g_pads[ap].end_pct < 100)) {
            size_t i0 = (size_t(g_pads[ap].start_pct) * smp.size()) / 100;
            size_t i1 = (size_t(g_pads[ap].end_pct) * smp.size()) / 100;
            if (i1 > i0 + 8) {
                kill_voices_for_pad(ap);
                smp = std::vector<float>(smp.begin() + i0, smp.begin() + i1);
                g_pads[ap].start_pct = 0; g_pads[ap].end_pct = 100;
                set_hw_status("SAMPLE TRUNCATED");
                audition = true;
            }
        }
    } else if (fld == 6) {
        std::string cur_nm = g_pads[ap].name.empty() ? ("PAD_" + std::to_string(ap + 1)) : g_pads[ap].name;
        naming_open(0, cur_nm);
        return;
    } else if (fld == 7) {
        const int svals[4] = { 2, 4, 8, 16 };
        int cur = g_chop_slices.load(), idx = 3;
        for (int i = 0; i < 4; ++i) if (svals[i] == cur) idx = i;
        g_chop_slices = svals[std::clamp(idx + (delta > 0 ? 1 : -1), 0, 3)];
    }
    if (audition) trigger_pad_custom(ap, 115, 0, false, false, false);
}
std::atomic<int> g_learn_pad(-1);
std::atomic<bool> g_full_level(false);
std::atomic<bool> g_rec_held(false);
std::atomic<bool> g_overdub_held(false);
static std::atomic<bool> g_shift_held(false);
static uint64_t g_last_pad_ms[16]{};

uint8_t g_pad_notes[16] = {
    0x25, 0x24, 0x2A, 0x52,
    0x28, 0x26, 0x2E, 0x2C,
    0x30, 0x2F, 0x2D, 0x2B,
    0x31, 0x37, 0x33, 0x35
};

void load_padmap() {
    std::ifstream f("padmap.cfg", std::ios::binary);
    if (f) f.read(reinterpret_cast<char*>(g_pad_notes), 16);
}

void save_padmap() {
    std::ofstream f("padmap.cfg", std::ios::binary | std::ios::trunc);
    if (f) f.write(reinterpret_cast<const char*>(g_pad_notes), 16);
}

void set_hw_status(const std::string& s) {
    std::lock_guard<std::mutex> lk(g_hw_mutex);
    g_hw_status = s;
}

void adjust_cursor_field(int delta) {
    int pad = g_last_pad.load();
    if (pad < 0 || pad >= NUM_PADS) pad = 0;
    int fld = g_cursor_field.load();

    if (fld == 0)      g_bpm = std::clamp(g_bpm.load() + delta, 40, 240);
    else if (fld == 1) g_tc_index = std::clamp(g_tc_index.load() + delta, 0, 5);
    else if (fld == 2) g_swing = std::clamp(g_swing.load() + delta, 50, 75);
    else if (fld == 3) { g_pads[pad].volume_pct = std::clamp(g_pads[pad].volume_pct + delta * 2, 0, 100); record_auto_event(pad, 0, g_pads[pad].volume_pct); }
    else if (fld == 4) { g_pads[pad].pan = std::clamp(g_pads[pad].pan + delta * 2, -50, 50); record_auto_event(pad, 1, g_pads[pad].pan); }
    else if (fld == 5) { g_pads[pad].tune_semitones = std::clamp(g_pads[pad].tune_semitones + delta, -24, 24); record_auto_event(pad, 2, g_pads[pad].tune_semitones); }
    else if (fld == 6) { g_pads[pad].decay_pct = std::clamp(g_pads[pad].decay_pct + delta * 2, 5, 100); record_auto_event(pad, 3, g_pads[pad].decay_pct); }
    else if (fld == 7) { g_pads[pad].cutoff_pct = std::clamp(g_pads[pad].cutoff_pct + delta * 2, 0, 100); record_auto_event(pad, 4, g_pads[pad].cutoff_pct); }
    else if (fld == 8) { g_pads[pad].reso_pct = std::clamp(g_pads[pad].reso_pct + delta * 2, 0, 100); record_auto_event(pad, 5, g_pads[pad].reso_pct); }
    else if (fld == 9) g_pads[pad].mute_group = std::clamp(g_pads[pad].mute_group + (delta > 0 ? 1 : -1), 0, 4);
}

int find_pad_by_note(uint8_t note) {
    for (int i = 0; i < 16; ++i) {
        if (g_pad_notes[i] == note) return i;
    }
    return -1;
}


static void send_hw_led_once(uint8_t id, bool on) {
    uint8_t v = on ? 0x7F : 0x00;
    uint8_t pkt[8] = { 0x09, 0x90, id, v, 0x0B, 0xB0, id, v };
    std::lock_guard<std::mutex> lk(g_usb_tx_mutex);
    if (g_usb_handle) {
        int act = 0;
        libusb_bulk_transfer(g_usb_handle, HwConfig::USB_EP_LCD_OUT, pkt, 8, &act, 20);
    }
}

static void update_bridge_leds(uint8_t btn, bool press) {
    if (!press) return;
    static bool s_play = false, s_rec = false, s_odub = false;
    if (btn == HwConfig::NOTE_PLAY_ALT || btn == HwConfig::CC_PLAY) {
        s_play = !s_play;
        if (!s_play) { s_rec = false; s_odub = false; }
    } else if (btn == HwConfig::NOTE_PLAY_START_ALT || btn == HwConfig::CC_PLAY_START) {
        s_play = true;
    } else if (btn == HwConfig::NOTE_STOP_ALT || btn == HwConfig::CC_STOP) {
        s_play = false; s_rec = false; s_odub = false;
    } else if (btn == HwConfig::NOTE_REC_ALT || btn == HwConfig::CC_REC) {
        s_rec = !s_rec; if (s_rec) s_odub = false;
    } else if (btn == HwConfig::NOTE_OVERDUB_ALT || btn == HwConfig::CC_OVERDUB) {
        s_odub = !s_odub; if (s_odub) s_rec = false;
    } else {
        return;
    }
    send_hw_led_once(0x52, s_play); // PLAY LED
    send_hw_led_once(0x49, s_rec);  // REC LED
    send_hw_led_once(0x50, s_odub); // OVERDUB LED
}

void handle_hw_midi_msg(uint8_t b0, uint8_t st, uint8_t d1, uint8_t d2) {
    {
        char hexbuf[32];
        std::snprintf(hexbuf, sizeof(hexbuf), "%02X %02X %02X %02X", b0, st, d1, d2);
        std::lock_guard<std::mutex> lk(g_hw_mutex);
        g_last_event_hex = hexbuf;
    }

    uint8_t cmd = st & 0xF0;
    if (g_bridge_mode) {
        uint8_t ch = st & 0x0F;
        bool press = (cmd == 0x90 && d2 > 0);
        // Handle dedicated screen/function codes 0x64..0x6F on ANY channel (Ch 1 or Ch 10)
        if ((cmd == 0x90 || cmd == 0x80) && d1 >= 0x64 && d1 <= 0x6F) {
            uint8_t val = press ? 127 : 0;
            uint8_t mapped = (d1 == 0x64) ? 0x78 : (d1 == 0x6E ? 0x31 : d1);
            midi_out_send_bridge_msg(0xB0, mapped, val);
            update_bridge_leds(mapped, press);
            return;
        }
        if ((cmd == 0x90 || cmd == 0x80) && ch != 0x09) {
            uint8_t val = press ? 127 : 0;
            uint8_t mapped = d1;
            if (d1 == 0x71)                               mapped = 0x7B; // Hardware AFTER/ASSIGN (Note 0x71) -> CC 0x7B
            else if (d1 == HwConfig::NOTE_REC_ALT)             mapped = HwConfig::CC_REC;
            else if (d1 == HwConfig::NOTE_OVERDUB_ALT)    mapped = HwConfig::CC_OVERDUB;
            else if (d1 == HwConfig::NOTE_STOP_ALT)       mapped = HwConfig::CC_STOP;
            else if (d1 == HwConfig::NOTE_PLAY_ALT)       mapped = HwConfig::CC_PLAY;
            else if (d1 == HwConfig::NOTE_PLAY_START_ALT) mapped = HwConfig::CC_PLAY_START;
            midi_out_send_bridge_msg(0xB0, mapped, val);
            update_bridge_leds(mapped, press);
        } else if (cmd == 0xB0) {
            if (d1 >= HwConfig::CC_QLINK_TUNE && d1 <= HwConfig::CC_QLINK_RESO) {
                static int s_slider_val = 64;
                int delta = (d2 < 64) ? int(d2) : int(d2) - 128;
                s_slider_val = std::clamp(s_slider_val + delta * 2, 0, 127);
                midi_out_send_bridge_msg(0xB0, 0x10, uint8_t(s_slider_val));
            } else {
                midi_out_send_bridge_msg(0xB0, d1, d2);
                update_bridge_leds(d1, d2 > 0);
            }
        }
    }

    // Poly Aftertouch
    if (cmd == 0xA0) {
        int local = find_pad_by_note(d1);
        if (local >= 0 && g_pad_held_vel[local].load() > 0) {
            g_pad_held_vel[local] = g_full_level.load() ? 127 : std::max<uint8_t>(15, d2);
        }
        return;
    }

    // Note On / Note Off (Pads, Transport & Function Buttons)
    if (cmd == 0x90 || cmd == 0x80) {
        bool is_press = (cmd == 0x90 && d2 > 0);
        int local_step_chk = find_pad_by_note(d1);
        if (local_step_chk >= 0 && is_press && g_step_mode.load() && g_shift_held.load()) {
            int tp = (g_current_bank.load() * 16) + local_step_chk;
            bool nm = !g_pad_muted[tp].load();
            g_pad_muted[tp] = nm;
            g_last_pad = tp;
            set_hw_status(nm ? "TRACK MUTED" : "TRACK UNMUTED");
            return;
        }
        if (d1 == 0x31 && (st & 0x0F) == 0x00) { g_shift_held = is_press; return; }
        int learn = g_learn_pad.load();

        if (is_press && learn >= 0 && learn < 16 && (st & 0x0F) == 0x09) {
            g_pad_notes[learn] = d1;
            save_padmap();
            g_learn_pad = (learn + 1 < 16) ? (learn + 1) : -1;
            handle_pad_hit(learn, d2);
            return;
        }

        if ((st & 0x0F) == 0x09) {
            int local = find_pad_by_note(d1);
            if (local >= 0) {
                if (is_press) {
                    uint64_t now_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now().time_since_epoch()).count();
                    if (now_ms - g_last_pad_ms[local] < 8) return;
                    g_last_pad_ms[local] = now_ms;

                    uint8_t vel = g_full_level.load()
                        ? 127
                        : static_cast<uint8_t>(std::clamp(int(std::pow(d2 / 127.0f, 0.82f) * 112.0f + 15.0f), 15, 127));
                    g_pad_held_vel[local] = vel;

                    if (g_step_mode.load()) {
                        int ap = g_last_pad.load();
        if (d1 == 0x6F && !g_browser_view.load() && !g_trim_view.load()) {
            if (g_step_mode.load() && g_shift_held.load()) { save_numbered_beat(); return; }
            if (!g_step_mode.load()) {
                if (g_shift_held.load()) save_numbered_beat();
                else save_numbered_kit();
                return;
            }
        }
        if (d1 == 0x71 && (st & 0x0F) == 0x00) {
            bool nxt = !g_qlink_auto.load();
            g_qlink_auto = nxt;
            set_hw_status(nxt ? "Q-LINK AUTO WRITE: ON" : "Q-LINK AUTO WRITE: OFF");
            return;
        }
        if (d1 == HwConfig::BTN_MIDI_MENU) { bool m = !g_midi_menu.load(); g_midi_menu = m; if (m) { g_trim_view = false; g_step_mode = false; } set_hw_status(m ? "MIDI SETUP MENU" : "MAIN SCREEN"); return; }
                        int sb = g_step_bar.load();
                        toggle_step_event(ap, sb, local, vel);
                        if (has_step_event(ap, sb, local)) trigger_pad(ap, vel, false);
                    } else {
                        handle_pad_hit(local, vel);
                    }
                } else {
                    g_pad_held_vel[local] = 0;
                }
            }
            return;
        }

        // Transport Buttons via MIDI Note (MPC Renaissance Raw USB)
            if (d1 == HwConfig::NOTE_REC_ALT) {
            g_rec_held = is_press;
            if (is_press) {
                if (g_sampler_view.load()) { sampler_arm_or_rec(); return; }
                bool nxt = !g_recording.load();
                g_recording = nxt;
                if (nxt) g_overdub = false;
                set_hw_status(nxt ? "REC: ARMED" : "REC: OFF");
            }
            return;
        }
        if (d1 == HwConfig::NOTE_OVERDUB_ALT) {
            g_overdub_held = is_press;
            if (is_press) {
                bool nxt = !g_overdub.load();
                g_overdub = nxt;
                if (nxt) g_recording = false;
                set_hw_status(nxt ? "OVERDUB: ARMED" : "OVERDUB: OFF");
            }
            return;
        }
        if (d1 == HwConfig::NOTE_STOP_ALT) {
            if (is_press) {
                if (g_sampler_view.load()) { sampler_stop_and_handoff(); return; }
                g_playing = false;
                g_recording = false;
                g_overdub = false;
                set_hw_status("STOPPED");
            }
            return;
        }
        if (d1 == HwConfig::NOTE_PLAY_START_ALT) {
            if (is_press) {
                if (g_browser_view.load()) { browser_enter(false); return; }
                if (g_sampler_view.load()) { sampler_force_rec(); return; }
                if (g_rec_held.load()) {
                    std::lock_guard<std::mutex> lk(g_seq_mutex);
                    g_sequences[g_cur_seq.load()].clear();
                    g_recording = true;
                    g_overdub = false;
                    set_hw_status("CLEARED SEQ -> RECORDING");
                } else if (g_overdub_held.load()) {
                    g_overdub = true;
                    g_recording = false;
                    set_hw_status("OVERDUBBING FROM 1.1");
                } else {
                    set_hw_status("PLAY START (1.1)");
                }
                g_current_tick = 0;
                g_playing = true;
            }
            return;
        }
        if (d1 == HwConfig::NOTE_PLAY_ALT) {
            if (is_press) {
                if (g_browser_view.load()) { browser_enter(false); return; }
                if (g_rec_held.load()) {
                    g_recording = true;
                    g_overdub = false;
                    g_playing = true;
                    set_hw_status("PUNCH-IN RECORDING");
                } else if (g_overdub_held.load()) {
                    g_overdub = true;
                    g_recording = false;
                    g_playing = true;
                    set_hw_status("OVERDUBBING");
                } else {
                    bool nxt = !g_playing.load();
                    g_playing = nxt;
                    set_hw_status(nxt ? "PLAYING" : "PAUSED");
                }
            }
            return;
        }

        if (!is_press) return;
        if (d1 <= 0x03 || (d1 == 0x07 || d1 == 0x08 || d1 == 0x0A || d1 == 0x0B) || (d1 >= 0x10 && d1 <= 0x1F) ||
            (d1 >= 0x54 && d1 <= 0x57) || d1 == 0x60 || d1 == 0x61) {
            return;
        }

        int ap = g_last_pad.load();
        if (g_naming_view.load()) {
            if (d1 == 0x6F || d1 == HwConfig::BTN_NOTE_REPEAT) { naming_confirm(); return; }
            if (d1 == HwConfig::BTN_BROWSE || d1 == HwConfig::BTN_BROWSE_ALT) { g_naming_view = false; set_hw_status("NAMING CANCELLED"); return; }
            if (d1 == HwConfig::BTN_CURSOR_LEFT)  { naming_move_pos(-1); return; }
            if (d1 == HwConfig::BTN_CURSOR_RIGHT) { naming_move_pos(1); return; }
            if (d1 == HwConfig::BTN_CURSOR_UP)    { naming_scroll_char(1); return; }
            if (d1 == HwConfig::BTN_CURSOR_DOWN)  { naming_scroll_char(-1); return; }
            if (d1 == HwConfig::BTN_ERASE_PAD || d1 == 0x09) {
                std::lock_guard<std::mutex> lk(g_hw_mutex);
                g_naming_buf[std::clamp(g_naming_pos.load(), 0, 11)] = ' ';
                return;
            }
            return;
        }
        if (g_browser_view.load()) {
            if (d1 == HwConfig::BTN_SEQ_PREV) {
                naming_open(1, "KIT_01");
                return;
            }
            if (d1 == HwConfig::BTN_SEQ_NEXT || d1 == HwConfig::BTN_NOTE_REPEAT) {
                naming_open(2, "BEAT_01");
                return;
            }
            if (d1 == 0x6F) {
                if (g_shift_held.load()) {
                    std::string low = g_browser_dir;
                    for (char& c : low) c = char(std::tolower(static_cast<unsigned char>(c)));
                    if (low.find("beat") != std::string::npos) naming_open(2, "BEAT_01");
                    else naming_open(1, "KIT_01");
                } else {
                    browser_enter(true);
                }
                return;
            }
        }
        if (d1 == HwConfig::BTN_MIDI_MENU) { bool m = !g_midi_menu.load(); g_midi_menu = m; if (m) { g_trim_view = false; g_step_mode = false; } set_hw_status(m ? "MIDI SETUP MENU" : "MAIN SCREEN"); return; }

        if (d1 == HwConfig::BTN_FULL_LEVEL) g_full_level = !g_full_level.load();
        else if (d1 == HwConfig::BTN_NOTE_REPEAT) g_note_repeat = !g_note_repeat.load();
        else if (d1 == HwConfig::BTN_METRONOME) {
            bool nxt = !g_metronome.load();
            g_metronome = nxt;
            set_hw_status(nxt ? "METRONOME: ON" : "METRONOME: OFF");
        } else if (d1 == HwConfig::BTN_TRIM_CHOP) {
            if (g_shift_held.load()) {
                bool nxt = !g_sampler_view.load();
                g_sampler_view = nxt;
                if (nxt) { g_trim_view = false; g_step_mode = false; set_hw_status("SAMPLER: [REC] ARM  [STOP] CHOP"); }
                else { sampler_stop_and_handoff(); }
            } else if (g_sampler_view.load()) {
                sampler_stop_and_handoff();
            } else if (!g_trim_view.load()) { g_trim_view = true; g_step_mode = false; }
            else { auto_chop_pad_to_bank(ap, g_current_bank.load()); g_trim_view = false; set_hw_status("AUTO-CHOPPED -> 16 PADS"); }
        } else if (d1 == HwConfig::BTN_STEP_SEQ) {
            bool next = !g_step_mode.load();
            g_step_mode = next;
            if (next) g_trim_view = false;
        } else if (d1 == HwConfig::BTN_SEQ_PREV) {
            if (g_sampler_view.load()) sampler_cycle_input();
            else switch_sequence((g_cur_seq.load() + NUM_SEQS - 1) % NUM_SEQS);
        } else if (d1 == HwConfig::BTN_SEQ_NEXT) {
            if (g_sampler_view.load()) sampler_toggle_monitor();
            else switch_sequence((g_cur_seq.load() + 1) % NUM_SEQS);
        }
        else if (d1 == HwConfig::BTN_SONG_MODE) g_song_mode = !g_song_mode.load();
        else if (d1 == HwConfig::BTN_SEQ_COPY) {
            int cur = g_cur_seq.load(), nxt = (cur + 1) % NUM_SEQS;
            std::lock_guard<std::mutex> lk(g_seq_mutex);
            g_sequences[nxt] = g_sequences[cur];
            g_cur_seq = nxt;
        } else if (d1 == HwConfig::BTN_BANK_A) g_current_bank = 0;
        else if (d1 == HwConfig::BTN_BANK_B) g_current_bank = 1;
        else if (d1 == HwConfig::BTN_BANK_C) g_current_bank = 2;
        else if (d1 == HwConfig::BTN_BANK_D) g_current_bank = 3;
        else if (d1 == HwConfig::BTN_16_LEVELS) g_16_levels_mode = (g_16_levels_mode.load() + 1) % 3;
        else if (d1 == HwConfig::BTN_BROWSE || d1 == HwConfig::BTN_BROWSE_ALT) { browser_toggle(); return; }

            else if (d1 == HwConfig::BTN_ERASE_PAD || d1 == 0x09) {
            if (g_shift_held.load()) {
                clear_pad_automation(ap);
                set_hw_status("CLEARED PAD AUTOMATION");
            } else {
                std::lock_guard<std::mutex> lk(g_seq_mutex);
                auto& seq = g_sequences[g_cur_seq.load()];
                seq.erase(std::remove_if(seq.begin(), seq.end(), [&](const SeqEvent& e) { return e.pad == ap; }), seq.end());
                set_hw_status("CLEARED PAD NOTES");
            }
        }
        else if (d1 == HwConfig::BTN_BAR_PREV || d1 == HwConfig::BTN_BAR_NEXT) {
            int dir = (d1 == HwConfig::BTN_BAR_NEXT) ? 1 : -1;
            int bar_ticks = PPQN * 4;
            int cur_bar = g_current_tick.load() / bar_ticks;
            int max_b = g_step_mode.load() ? 4 : 2;
            int nxt_bar = (g_step_bar.load() + dir + max_b) % max_b;
            g_step_bar = nxt_bar;
            if (g_step_mode.load()) g_last_step = nxt_bar * 16 + (g_last_step.load() % 16);
            else g_current_tick = nxt_bar * bar_ticks;
            set_hw_status(nxt_bar == 0 ? "LOCATE: BAR 1.1" : "LOCATE: BAR 2.1");
        }
        else if (d1 == HwConfig::BTN_CURSOR_UP) {
            if (g_browser_view.load()) { browser_scroll(-1); return; }
            if (g_step_mode.load()) { int b = (ap / 16) * 16; g_last_pad = b + ((ap % 16) + 15) % 16; return; }
            if (g_trim_view.load()) { g_trim_field = (g_trim_field.load() + 7) % 8; return; }
            if (g_sampler_view.load()) { sampler_adjust_threshold(1); return; }
            if (g_midi_menu.load()) { g_midi_field = (g_midi_field.load() + 3) % 4; return; }
            g_cursor_field = (g_cursor_field.load() + 5) % 10;
        }
        else if (d1 == HwConfig::BTN_CURSOR_DOWN) {
            if (g_browser_view.load()) { browser_scroll(1); return; }
            if (g_step_mode.load()) { int b = (ap / 16) * 16; g_last_pad = b + ((ap % 16) + 1) % 16; return; }
            if (g_trim_view.load()) { g_trim_field = (g_trim_field.load() + 1) % 8; return; }
            if (g_sampler_view.load()) { sampler_adjust_threshold(-1); return; }
            if (g_midi_menu.load()) { g_midi_field = (g_midi_field.load() + 1) % 4; return; }
            g_cursor_field = (g_cursor_field.load() + 5) % 10;
        }
        else if (d1 == HwConfig::BTN_CURSOR_LEFT) {
            if (g_browser_view.load()) { browser_up_dir(); return; }
            if (g_step_mode.load()) { int ns = (g_last_step.load() + MAX_PAD_STEPS - 1) % MAX_PAD_STEPS; g_last_step = ns; g_step_bar = ns / 16; return; }
            if (g_trim_view.load()) { g_trim_field = (g_trim_field.load() + 7) % 8; return; }
            if (g_sampler_view.load()) { sampler_cycle_input(); return; }
            if (g_midi_menu.load()) { midi_out_adjust_field(-1); return; }
            g_cursor_field = (g_cursor_field.load() + 9) % 10;
        }
        else if (d1 == HwConfig::BTN_CURSOR_RIGHT) {
            if (g_browser_view.load()) { browser_enter(true); return; }
            if (g_step_mode.load()) { int ns = (g_last_step.load() + 1) % MAX_PAD_STEPS; g_last_step = ns; g_step_bar = ns / 16; return; }
            if (g_trim_view.load()) { g_trim_field = (g_trim_field.load() + 1) % 8; return; }
            if (g_sampler_view.load()) { sampler_cycle_input(); return; }
            if (g_midi_menu.load()) { midi_out_adjust_field(1); return; }
            g_cursor_field = (g_cursor_field.load() + 1) % 10;
        }
    }
    // Control Change (Transport Buttons, Data Wheel, Q-Link Pots)
    else if (cmd == 0xB0) {
        if (d1 == HwConfig::CC_REC) {
            g_rec_held = (d2 > 0);
            if (d2 > 0) {
                if (g_sampler_view.load()) { sampler_arm_or_rec(); return; }
                bool nxt = !g_recording.load();
                g_recording = nxt;
                if (nxt) g_overdub = false;
                set_hw_status(nxt ? "REC: ARMED" : "REC: OFF");
            }
        } else if (d1 == HwConfig::CC_OVERDUB) {
            g_overdub_held = (d2 > 0);
            if (d2 > 0) {
                bool nxt = !g_overdub.load();
                g_overdub = nxt;
                if (nxt) g_recording = false;
                set_hw_status(nxt ? "OVERDUB: ARMED" : "OVERDUB: OFF");
            }
        } else if (d1 == HwConfig::CC_STOP && d2 > 0) {
            if (g_sampler_view.load()) { sampler_stop_and_handoff(); return; }
            g_playing = false;
            g_recording = false;
            g_overdub = false;
            set_hw_status("STOPPED");
        } else if (d1 == HwConfig::CC_PLAY_START && d2 > 0) {
            if (g_sampler_view.load()) { sampler_force_rec(); return; }
            if (g_rec_held.load()) {
                std::lock_guard<std::mutex> lk(g_seq_mutex);
                g_sequences[g_cur_seq.load()].clear();
                g_recording = true;
                g_overdub = false;
                set_hw_status("CLEARED SEQ -> RECORDING");
            } else if (g_overdub_held.load()) {
                g_overdub = true;
                g_recording = false;
                set_hw_status("OVERDUBBING FROM 1.1");
            } else {
                set_hw_status("PLAY START (1.1)");
            }
            g_current_tick = 0;
            g_playing = true;
        } else if (d1 == HwConfig::CC_PLAY && d2 > 0) {
            if (g_rec_held.load()) {
                g_recording = true;
                g_overdub = false;
                g_playing = true;
                set_hw_status("PUNCH-IN RECORDING");
            } else if (g_overdub_held.load()) {
                g_overdub = true;
                g_recording = false;
                g_playing = true;
                set_hw_status("OVERDUBBING");
            } else {
                bool nxt = !g_playing.load();
                g_playing = nxt;
                set_hw_status(nxt ? "PLAYING" : "PAUSED");
            }

        } else if (d1 == HwConfig::CC_DATA_WHEEL) {
            int delta = (d2 < 64) ? int(d2) : int(d2) - 128;
            if (delta != 0) { if (g_naming_view.load()) naming_scroll_char(delta); else if (g_browser_view.load()) browser_scroll(delta); else if (g_sampler_view.load()) sampler_adjust_threshold(delta); else if (g_trim_view.load()) trim_editor_adjust(delta); else if (g_step_mode.load()) { int ap2 = g_last_pad.load(); if (g_shift_held.load()) { set_pad_loop_steps(ap2, g_pad_loop_steps[ap2].load() + delta); set_hw_status("PAD LEN: " + std::to_string(g_pad_loop_steps[ap2].load()) + " STEPS"); } else { int abs_s = g_last_step.load(), b = abs_s / 16, stp = abs_s % 16; adjust_step_velocity(ap2, b, stp, delta * 6); uint8_t v = get_step_velocity(ap2, b, stp); if (v > 0) trigger_pad(ap2, v, false); } } else adjust_cursor_field(delta); }
             } else if ((d1 >= HwConfig::CC_QLINK_TUNE && d1 <= HwConfig::CC_QLINK_RESO) ||
                   d1 == HwConfig::CC_POT_VOLUME || d1 == HwConfig::CC_POT_BPM || d1 == HwConfig::CC_POT_SWING) {
            int delta = (d2 < 64) ? int(d2) : int(d2) - 128;
            if (delta != 0) {
                if (d1 == HwConfig::CC_POT_BPM)        g_bpm = std::clamp(g_bpm.load() + delta, 40, 240);
                else if (d1 == HwConfig::CC_POT_SWING) g_swing = std::clamp(g_swing.load() + delta, 50, 75);
                else if (g_trim_view.load()) {
                    if (d1 == HwConfig::CC_QLINK_TUNE)        { g_trim_field = 0; trim_editor_adjust(delta); }
                    else if (d1 == HwConfig::CC_QLINK_DECAY)  { g_trim_field = 1; trim_editor_adjust(delta); }
                    else if (d1 == HwConfig::CC_QLINK_CUTOFF) { g_trim_field = 2; trim_editor_adjust(delta > 0 ? 1 : -1); }
                    else if (d1 == HwConfig::CC_QLINK_RESO)   { g_trim_field = 7; trim_editor_adjust(delta > 0 ? 1 : -1); }
                } else if (g_step_mode.load()) {
                    int pad = g_last_pad.load();
                    if (d1 == HwConfig::CC_QLINK_TUNE && pad >= 0 && pad < NUM_PADS) {
                        set_pad_loop_steps(pad, g_pad_loop_steps[pad].load() + delta);
                        set_hw_status("PAD LEN: " + std::to_string(g_pad_loop_steps[pad].load()) + " STEPS");
                    }
                } else if (!g_step_mode.load()) {
                    int pad = g_last_pad.load();
                    if (pad >= 0 && pad < NUM_PADS) {
                    if (d1 == HwConfig::CC_QLINK_TUNE)        { g_pads[pad].tune_semitones = std::clamp(g_pads[pad].tune_semitones + delta, -24, 24); record_auto_event(pad, 2, g_pads[pad].tune_semitones); }
else if (d1 == HwConfig::CC_QLINK_DECAY)  { g_pads[pad].decay_pct = std::clamp(g_pads[pad].decay_pct + delta * 2, 5, 100); record_auto_event(pad, 3, g_pads[pad].decay_pct); }
else if (d1 == HwConfig::CC_QLINK_CUTOFF) { g_pads[pad].cutoff_pct = std::clamp(g_pads[pad].cutoff_pct + delta * 2, 0, 100); record_auto_event(pad, 4, g_pads[pad].cutoff_pct); }
else if (d1 == HwConfig::CC_QLINK_RESO)   { g_pads[pad].reso_pct = std::clamp(g_pads[pad].reso_pct + delta * 2, 0, 100); record_auto_event(pad, 5, g_pads[pad].reso_pct); }
else if (d1 == HwConfig::CC_POT_VOLUME)   { g_pads[pad].volume_pct = std::clamp(g_pads[pad].volume_pct + delta * 2, 0, 100); record_auto_event(pad, 0, g_pads[pad].volume_pct); }
 
                    }
                }
            }
        }
    }
}

void usb_hardware_thread() {
  
    load_padmap();
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);

    while (g_running) {
        libusb_context* ctx = nullptr;
        if (libusb_init(&ctx) != 0) { Sleep(500); continue; }

        libusb_device_handle* h = libusb_open_device_with_vid_pid(ctx, HwConfig::USB_VID, HwConfig::USB_PID);
        if (!h) { set_hw_status("USB: WAITING..."); libusb_exit(ctx); Sleep(500); continue; }

        libusb_set_configuration(h, 1);
        libusb_set_auto_detach_kernel_driver(h, 1);
        libusb_claim_interface(h, 0);
        libusb_claim_interface(h, 1);

        mpc_lcd::unlock_screen(h);
        Sleep(60);

        mpc_lcd::Framebuffer fb;
        uint64_t t0 = 0;
        { std::lock_guard<std::mutex> lk(g_usb_tx_mutex); g_usb_handle = h; }
        set_hw_status("USB LIBUSB: ONLINE");

        unsigned char buf[64];
        int act = 0;

        while (g_running) {
            int r = libusb_bulk_transfer(h, HwConfig::USB_EP_MIDI_IN, buf, 64, &act, 2);
            if (r == 0 && act >= 4) {
                for (int k = 0; k + 3 < act; k += 4) {
                    uint8_t c = buf[k] & 15;
                    if (c >= 8 && c <= 11) {
                        handle_hw_midi_msg(buf[k], buf[k + 1], buf[k + 2], buf[k + 3]);
                    }
                }
            } else if (r != LIBUSB_ERROR_TIMEOUT && r != 0) {
                break;
            }

            uint64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
            if (now - t0 >= HwConfig::LCD_REFRESH_MS) {
                if (!g_bridge_mode) {
                    static int prev_p = -1, prev_r = -1, prev_o = -1;
                    int cur_p = g_playing.load() ? 1 : 0;
                    int cur_r = (g_recording.load() || g_sampler_state.load() != SamplerState::IDLE) ? 1 : 0;
                    int cur_o = g_overdub.load() ? 1 : 0;
                    if (cur_p != prev_p) { send_hw_led_once(0x52, cur_p == 1); prev_p = cur_p; }
                    if (cur_r != prev_r) { send_hw_led_once(0x49, cur_r == 1); prev_r = cur_r; }
                    if (cur_o != prev_o) { send_hw_led_once(0x50, cur_o == 1); prev_o = cur_o; }
                    static int prev_bnk = -1, prev_fl = -1, prev_16 = -1, prev_nr = -1, prev_st = -1, prev_tr = -1;
                    int cur_bnk = g_current_bank.load();
                    int cur_fl  = g_full_level.load() ? 1 : 0;
                    int cur_16  = (g_16_levels_mode.load() > 0) ? 1 : 0;
                    int cur_nr  = g_note_repeat.load() ? 1 : 0;
                    int cur_st  = g_step_mode.load() ? 1 : 0;
                    int cur_tr  = (g_trim_view.load() || g_sampler_view.load()) ? 1 : 0;
                    if (cur_bnk != prev_bnk) {
                        for (int b = 0; b < 4; ++b) send_hw_led_once(uint8_t(HwConfig::BTN_BANK_A + b), cur_bnk == b);
                        prev_bnk = cur_bnk;
                    }
                    if (cur_fl != prev_fl) { send_hw_led_once(HwConfig::BTN_FULL_LEVEL, cur_fl == 1); prev_fl = cur_fl; }
                    if (cur_16 != prev_16) { send_hw_led_once(HwConfig::BTN_16_LEVELS, cur_16 == 1); prev_16 = cur_16; }
                    if (cur_nr != prev_nr) { send_hw_led_once(HwConfig::BTN_NOTE_REPEAT, cur_nr == 1); prev_nr = cur_nr; }
                    if (cur_st != prev_st) { send_hw_led_once(HwConfig::BTN_STEP_SEQ, cur_st == 1); prev_st = cur_st; }
                    if (cur_tr != prev_tr) { send_hw_led_once(HwConfig::BTN_TRIM_CHOP, cur_tr == 1); prev_tr = cur_tr; }
                }
                if (g_bridge_mode) mpc_lcd::render_vmpc_mirror(fb); else mpc_lcd::render_openmpc3000(fb);
                mpc_lcd::flush_dirty_rows(h, fb);
                t0 = now;
            }
        }

        set_hw_status("USB: DISCONNECTED");
        libusb_release_interface(h, 1);
        { std::lock_guard<std::mutex> lk(g_usb_tx_mutex); g_usb_handle = nullptr; }
        libusb_release_interface(h, 0);
        libusb_close(h);
        libusb_exit(ctx);
        Sleep(500);
    }
}
     