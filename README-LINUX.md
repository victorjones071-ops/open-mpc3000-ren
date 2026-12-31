# OpenMPC 3000 (Linux Edition)

Standalone C++17 sampler, step sequencer, and hardware controller engine for the **Akai MPC Renaissance** on Linux, featuring live 360x96 LCD screen rendering (`360x96`), direct USB pad/Q-Link control (`09E8:007F`), and low-latency ALSA audio (`snd-usb-ozzy`).

## Quick Install (Ubuntu / Debian)
1. Power on your MPC Renaissance and connect it via USB.
2. Open a terminal inside the `OpenMPC3000` folder and run:
   ```bash
   chmod +x install-linux.sh
   ./install-linux.sh
   ```
3. Unplug and replug the MPC Renaissance USB cable once so the new `udev` rule (`09E8`) applies.
4. Select **MPC Renaissance** as your Output Device in Ubuntu Sound Settings, then launch:
   ```bash
   ./OpenMPC3000
   ```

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
