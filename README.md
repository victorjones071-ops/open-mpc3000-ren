# OpenMPC 3000 (Linux Edition)

Standalone C++17 live sampler, step sequencer, and hardware controller engine for the **Akai MPC Renaissance** on Linux, featuring live `360x96` LCD screen rendering, direct USB pad/Q-Link control (`09E8:007F`), and 4-channel ALSA audio (`snd-usb-ozzy`).

## Quick Install (Ubuntu / Debian)
1. Power on your MPC Renaissance and connect it via USB.
2. Open a terminal inside the `OpenMPC3000` folder and run:
   ```bash
   chmod +x install-linux.sh
   ./install-linux.sh
   ```
3. Unplug and replug the MPC Renaissance USB cable once so the new `udev` rule (`09E8`) applies.
4. Launch OpenMPC 3000 (automatically opens `plughw:1,0` 4-channel playback & capture):
   ```bash
   ./OpenMPC3000
   ```

## Hardware Controls & Live Sampler (MPC Renaissance)
### Live Hardware Sampling (`Shift + Sample Edit`)
* **Open Live Sampler:** Hold **`SHIFT`** + press **`SAMPLE EDIT`**
* **Cycle Input Channel (`L+R Sum` / `Left` / `Right`):** **`F1`**
* **Adjust Trigger Threshold:** Turn the **Data Wheel (Jog Wheel)**
* **Arm Threshold Recording:** Press **`REC`** (starts recording automatically when input crosses threshold)
* **Force Immediate Recording:** Press **`PLAY START`**
* **Stop & Send to Sample Edit:** Press **`STOP`** (or **`SAMPLE EDIT`**) — automatically saves `samples/SMP_X.wav`, loads onto the active pad, and opens **Sample Edit / Trim**
* **Auto-Chop Across 16 Pads:** Press **`SAMPLE EDIT`** again while in Sample Edit view

### Hardware Knob Notes
* **Direct Monitor Knob:** Analog hardware crossfader between **Direct Analog Input (Full Left / CCW)** and **USB Computer Playback (Full Right / CW)**. Set to **12 o'clock** to hear both live input and MPC pads simultaneously.
* **Main Volume vs. Phones:** **Main Volume** controls the rear 1/4" Main Outs (`Out 1/2`), while the front **Phones** knob controls the headphone output.

## Keyboard & Mouse Shortcuts
### Pads & Banks
* **Trigger Pads 1–16:** `7 8 9 0` (Top row) / `A S D F` / `Q W E R` / `1 2 3 4` (Bottom row)
* **Switch Bank (A / B / C / D):** `Tab`
* **Select Prev / Next Pad:** `Page Up` / `Page Down`
* **MIDI Pad Learn Mode:** `L` (hit physical pads 1–16 in order to map `padmap.cfg`)
* **16 Levels Mode (Off / Velocity / Tune):** `V`
* **Cycle Mute Group (Off, 1–4):** `M`

### Transport & Sequencing
* **Play / Stop:** `Space`
* **Previous / Next Sequence (1–8):** `,` or `F1` / `.` or `F2`
* **Toggle Song Mode / Loop Mode:** `H` or `F3`
* **Copy Current Sequence to Next:** `;` or `F4`
* **Toggle Step Sequencer View:** `G`
* **Switch Step Bar (Bar 1 / Bar 2):** `N`
* **Adjust Step Velocity (- / +):** `[` / `]`
* **16-Level Velocity Ramp (in Step Mode):** `Y`
* **Cycle Timing Correct (OFF, 1/8, 1/8T, 1/16, 1/16T, 1/32):** `T`
* **Clear Active Pad Events from Sequence:** `X`

### LCD Parameters & Sample Editing
* **Move LCD Cursor:** `Left` / `Right` Arrow
* **Adjust Selected Parameter (BPM, TC, Swing, Vol, Pan, Tune, Decay, Cutoff, Reso, MG):** `Up` / `Down` Arrow
* **Toggle Waveform Trim View:** `J`
* **Trim Start / End Points:** `Z` / `C` (or `Left-Click` / `Right-Click` on the waveform)
* **Reverse Active Pad Sample:** `I`
* **Auto-Chop Active Sample Across 16 Pads:** `U`
* **Browse & Load `.wav` Sample to Active Pad:** `B`

### Save, Load & Export
* **Save / Load 64-Pad Kit (`kit.mpc3`):** `=` / `-`
* **Save / Load 8-Sequence Beat (`beat.mpc3`):** `K` / `O`
* **Export Master Mix to WAV (`render.wav`):** `P`

## License
This project is licensed under the **GNU GPLv3** — see the [LICENSE](LICENSE) file for details.

## Audio Driver Setup (`snd-usb-ozzy`)
For 4-channel ALSA audio support on the MPC Renaissance, install the open-source **`snd-usb-ozzy`** kernel driver by Marcel Bierling before running `./install-linux.sh` (or clone it into `ozzy_ref/` so `install-linux.sh` builds it automatically).

## Credits & Third-Party Licenses
* **Ozzy USB Audio & MIDI Driver (`snd-usb-ozzy`):** Created by **Marcel Bierling**, licensed under the **MIT License**. Used for non-class-compliant USB audio support on the Akai MPC Renaissance.
* **libusb:** Licensed under the **GNU LGPLv2.1**, used for direct USB HID/control communication (`09E8:007F`).
