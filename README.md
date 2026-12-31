# OpenMPC3000 Standalone (Akai MPC Renaissance Linux Edition)

Native C++20 / SDL2 / ALSA / `libusb-1.0` standalone groovebox, sampler, and polyrhythmic grid sequencer built directly for the **Akai MPC Renaissance** on Linux—no external MIDI or LCD bridge required.

## Features
* **Direct Hardware Integration (`libusb-1.0`):** Full velocity-sensitive pad input, 360×96 LCD graphics, transport LED feedback (`PLAY`, `REC`, `OVERDUB`), and mode/bank LED sync (`BANK A–D`, `FULL LEVEL`, `16 LEVELS`, `NOTE REPEAT`, `STEP SEQ`, `SAMPLE EDIT`).
* **Unified Polyrhythmic Grid Sequencer (1–64 Steps per Pad):** Every pad acts as its own independent track with custom step loop lengths (`1..64` steps), independent playhead wrapping, per-track muting, and 4-way cursor/Data Wheel navigation.
* **Live ALSA Sampler & 8-Field Manual Sample Editor:** Threshold-armed live audio capture (`plughw:1,0`), zoomed waveform view (`1X–8X`), Start/End trim via Q-Links, Reverse, 0 dB Normalize, Truncate, `SHIFT + Pad` slice assignment, and `2/4/8/16`-slice auto-chop.
* **Real-Time Per-Pad Q-Link Automation (`[Q-AUTO]`):** Record and replay `VOL`, `PAN`, `TUNE`, `DECAY`, `CUTOFF`, and `RESO` automation per pad, saved inside `.mpc3` beat files.
* **Sandboxed `samples/` Workspace & 12-Char On-Hardware Name Editor:** Browse, preview, name, and save `.wav` samples, 64-pad `.mpc3` kits, and `.mpc3` beats directly from the hardware.

## Build Instructions (Ubuntu / Debian)
```bash
sudo apt install build-essential cmake libsdl2-dev libsdl2-ttf-dev libusb-1.0-0-dev libasound2-dev
mkdir -p build && cd build
cmake .. && make -j\$(nproc)
./OpenMPC3000
```

See [CHEATSHEET.md](CHEATSHEET.md) for the complete hardware and keyboard control reference.

## System Architecture

```mermaid
flowchart LR
    HW["Akai MPC Renaissance<br/>(Pads, Q-Links, Buttons, 360x96 LCD, LEDs)"]
    USB["USB Hardware & LCD Thread<br/>(usb_hw.cpp / lcd_ui.cpp)"]
    SEQ["Polyrhythmic Sequencer & Automation<br/>(seq.cpp — 96 PPQN, 1-64 steps/pad)"]
    AUD["Audio Engine & SVF Filter<br/>(audio.cpp — ALSA Playback)"]
    SMP["Live Sampler Thread<br/>(sampler.cpp — ALSA Capture)"]
    UI["Desktop Mirror Window<br/>(main.cpp — SDL2 / .mpc3 I/O)"]
    DISK["samples/ Workspace<br/>(Drums / Chops / Kits / Beats)"]

    HW <-->|"libusb-1.0 Bulk/SysEx"| USB
    USB -->|"Pad Triggers & Q-Link Edits"| SEQ
    USB <-->|"State & Menu Views"| UI
    SEQ -->|"Per-Pad Ticks & AutoEvents"| AUD
    AUD -->|"plughw:1,0 Out"| HW
    HW -->|"plughw:1,0 In"| SMP
    SMP -->|"Captured WAV"| DISK
    UI <-->|"Load/Save .wav & .mpc3"| DISK
```

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for a detailed breakdown of each thread and module.
