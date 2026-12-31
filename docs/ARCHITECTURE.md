# OpenMPC3000 Standalone — System Architecture

OpenMPC3000 runs as a multi-threaded C++20 application communicating directly with the **Akai MPC Renaissance** hardware over USB (`libusb-1.0`) and ALSA audio/MIDI, eliminating the need for external bridge daemons.

## Thread & Module Overview

1. **Main UI Thread (`src/main.cpp` — SDL2 / SDL2_ttf):**
   * Renders the desktop mirror window, waveform editor, polyrhythmic step grid, file browser, and 12-character name editor at ~33 FPS.
   * Handles keyboard shortcuts, mouse clicks, and `.mpc3` kit/beat serialization (`kit_io_path`, `beat_io_path`).

2. **USB Hardware & 360×96 LCD Thread (`src/usb_hw.cpp`, `src/lcd_ui.cpp` — `libusb-1.0`):**
   * Reads raw bulk/interrupt MIDI packets from the MPC Renaissance (`VID 0x09E8`, `PID 0x001D` / `0x001E`): pads, Q-Link encoders, transport buttons, cursor keys, and Data Wheel.
   * Syncs faceplate LEDs (`PLAY`, `REC`, `OVERDUB`, `BANK A–D`, `FULL LEVEL`, `16 LEVELS`, `NOTE REPEAT`, `STEP SEQ`, `SAMPLE EDIT`) to engine state.
   * Renders the 1-bit 360×96 framebuffer (`mpc_lcd::Framebuffer`) and flushes dirty rows via Akai SysEx packets over bulk endpoint `USB_EP_LCD_OUT`.

3. **Real-Time Audio & Polyrhythmic Sequencer Thread (`src/audio.cpp`, `src/seq.cpp` — ALSA `plughw:1,0`):**
   * Advances the 96 PPQN master clock (`g_current_tick`) with MPC3000 swing (`apply_live_swing`).
   * Evaluates independent per-pad loop lengths (`g_pad_loop_steps[pad]`, `1..64` steps) and per-pad mute states (`g_pad_muted[pad]`).
   * Applies recorded per-pad Q-Link automation (`g_auto_sequences`) on every tick and mixes active polyphonic voices through a 2x oversampled State-Variable Lowpass Filter (`apply_svf_lowpass`) + stereo panner.

4. **Live ALSA Audio Capture Thread (`src/sampler.cpp`):**
   * Continuously monitors the MPC Renaissance 4-channel capture interface (`plughw:1,0`) with peak metering and threshold auto-arming.
   * Captures up to 60 seconds of mono/summed audio, applies click-free edge fades, writes 16-bit PCM `.wav` files into `samples/`, and hands off directly to the Sample Editor.

5. **External MIDI Out & Clock Sync (`src/midi_out.cpp` — ALSA Sequencer):**
   * Transmits live pad notes, transport start/stop, and 24 PPQN MIDI clock to hardware 5-pin DIN (`MPC REN DIN`) or virtual Linux MIDI ports.
