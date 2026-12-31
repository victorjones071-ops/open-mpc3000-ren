// C:\OpenMPC3000\src\usb_hw.h
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifdef _WIN32
#include <windows.h>
#else
#include "linux_compat.h"
#endif
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

#include "config.h"
#include "audio.h"
#include "lcd_ui.h"

extern std::mutex g_hw_mutex;
extern std::string g_hw_status;
extern std::string g_last_event_hex;
extern std::atomic<int> g_cursor_field;
extern std::atomic<bool> g_trim_view;
extern std::atomic<bool> g_browser_view;
extern std::atomic<int> g_browser_idx;
extern std::string g_browser_dir;
extern std::vector<std::string> g_browser_items;
void browser_toggle();
void browser_scroll(int delta);
void browser_enter(bool close_after = true);
void browser_up_dir();
bool load_mpc3_path(const std::string& filepath);
void save_numbered_kit();
void save_numbered_beat();
bool save_named_kit(const std::string& name);
bool save_named_beat(const std::string& name);
extern std::atomic<bool> g_naming_view;
extern std::atomic<int> g_naming_target; // 0=SAMPLE WAV, 1=KIT, 2=BEAT
extern std::atomic<int> g_naming_pos;
extern char g_naming_buf[13];
void naming_open(int target_type, const std::string& initial_name);
void naming_scroll_char(int delta);
void naming_move_pos(int delta);
void naming_confirm();
extern std::atomic<int> g_trim_field;
extern std::atomic<int> g_trim_zoom;
extern std::atomic<int> g_chop_slices;
void trim_editor_adjust(int delta);
void trim_editor_chop(int src_pad, int target_bank, int slices);
extern std::atomic<int> g_learn_pad;
extern std::atomic<bool> g_full_level;
extern std::atomic<bool> g_rec_held;
extern std::atomic<bool> g_overdub_held;
extern uint8_t g_pad_notes[16];

void load_padmap();
void save_padmap();
void set_hw_status(const std::string& s);
void adjust_cursor_field(int delta);
int find_pad_by_note(uint8_t note);
void handle_hw_midi_msg(uint8_t b0, uint8_t st, uint8_t d1, uint8_t d2);
void usb_hardware_thread();
void usb_hw_send_midi(uint8_t cable, uint8_t status, uint8_t d1, uint8_t d2);
 