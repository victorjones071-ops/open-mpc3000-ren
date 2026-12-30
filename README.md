# open-mpc3000-ren
Open-source MPC3000 engine for Akai MPC Renaissance on Linux. Full hardware control unlocked — free forever under AGPLv3.
# OpenMPC 3000 — Akai MPC Renaissance Quick Reference

## About This Build & Call for Contributors

This release is a **working foundation**—a basic setup built to unlock the Akai MPC Renaissance (`09E8:007F`) natively on Linux with a classic MPC3000-style workflow. 

The possibilities from here are endless, and **I'm actively looking for developers, audio hackers, and MPC enthusiasts to jump in and push this way further than it is right now.** Whether you want to expand the DSP engine, improve the LCD graphics, add deeper MIDI routing, or build out new sequencer features, pull requests and forks are completely welcome.

### Rules of the Road
* **Keep it free forever:** Because this project is licensed under **GNU AGPLv3**, anything you build on top of this code must remain open source and freely available to the community—no private forks or paywalls.
* **Clean-room code only:** Please only submit original open-source code. Do not upload copyrighted Akai firmware, ROMs, or proprietary files.

Updated now audio in and out is set up sampler has been added press shift then sample edit opens sampler press again to close 
edit sample is single button press sample edit 

## 1. Transport & Recording

| Function | MPC Renaissance Button | PC Key |
| :--- | :--- | :--- |
| **Play / Pause** | **PLAY** | `Spacebar` |
| **Restart from Bar 1.1** | **PLAY START** | — |
| **Stop & Disarm** | **STOP** | — |
| **Move Bar Back / Forward** | **START / END** (`<` / `>`) | — |
| **Wipe & Record from Bar 1.1** | Hold **REC** + **PLAY START** | — |
| **Punch-In Record** | Hold **REC** + **PLAY** | — |
| **Overdub (Layer Notes)** | Hold **OVERDUB** + **PLAY** | — |
| **Metronome Click ON / OFF** | **Button `0x46`** | — |
| **Cycle Timing Correct** | — | `T` |
| **Erase Active Pad Notes** | **ERASE** | `X` |
| **Full Level (Velocity 127)** | **FULL LEVEL** | — |

## 2. Pads, Banks & Performance

| Function | MPC Renaissance Control | PC Key |
| :--- | :--- | :--- |
| **Trigger Pads 1–16** | **Pads 1–16** | `1–4`, `Q–R`, `A–F`, `7–0` |
| **Switch Pad Banks (A–D)** | **BANK A / B / C / D** | `Tab` |
| **Previous / Next Pad (01–64)** | — | `Page Up` / `Page Down` |
| **Load WAV to Active Pad** | **BROWSER** | `B` |
| **Note Repeat ON / OFF** *(Hold pad to roll)* | **NOTE REPEAT** | `F5` |
| **16 Levels (Off / Velocity / Tune)** | **16 LEVEL** | `V` |
| **Cycle Mute Group (Off / 1–4)** | — | `M` |
| **Pad Learn Mode** *(Saves `padmap.cfg`)* | — | `L` |

## 3. Q-Link Knobs & LCD Mixer
* **Q-Link 1:** Pad Tune (`-24` to `+24` st)
* **Q-Link 2:** Pad Decay (`5%` to `100%`)
* **Q-Link 3:** Filter Cutoff (`0%` to `100%`)
* **Q-Link 4:** Filter Resonance (`0%` to `100%`)
* **Q-Link 8:** Pad Volume (`0%` to `100%`)
* **Q-Link 13:** Global Tempo (`40` to `240` BPM)
* **Q-Link 14:** Global Swing (`50%` to `75%`)
* **LCD Cursor Left / Right:** Highlight parameter (`BPM | TC | SWG | VOL | PAN` / `TUN | DEC | CUT | RES | MG`)
* **LCD Cursor Up / Down or Data Dial:** Adjust highlighted value

## 4. Sample Trim & Auto-Chop

| Function | MPC Renaissance / Mouse | PC Key |
| :--- | :--- | :--- |
| **Open Waveform Trim** | **SAMPLE EDIT** | `J` |
| **Set Start / End Point** | **Left-Click / Right-Click** on waveform | — |
| **Nudge Start (+5%) / End (-5%)** | — | `Z` / `C` |
| **Reverse / Invert Audio** | — | `I` |
| **16-Slice Auto-Chop** | **SAMPLE EDIT** *(2nd press)* | `U` |

## 5. Step Sequencer (8-Track Matrix)

| Function | MPC Renaissance / Mouse | PC Key |
| :--- | :--- | :--- |
| **Toggle Step Sequencer** | **STEP SEQ** | `G` |
| **Toggle Step ON / OFF** | **Hit Pad 1–16** or **Click Step** | — |
| **Switch Bar 1 / Bar 2** | — | `N` |
| **Decrease / Increase Velocity** | — | `[` / `]` |
| **16-Level Velocity Ramp** | — | `Y` |

## 6. Sequences, Song Mode & Menus

| Function | MPC Renaissance Button | PC Key |
| :--- | :--- | :--- |
| **Previous Sequence (1–8)** | **F1** | `,` |
| **Next Sequence (1–8)** | **F2** | `.` |
| **Toggle Song Mode (Loop / Chain)** | **F3** | `H` |
| **Copy Sequence to Next Slot** | **F4** | `;` |
| **Open MIDI Menu** | **F6** | `F6` |

## 7. Save, Load & Export (PC Keys)
* `=` / `-` : Save / Load all 64 pads & waveforms (`kit.mpc3`)
* `K` / `O` : Save / Load all 8 sequences & mix (`beat.mpc3`)
* `P` : Bounce active sequence (or full Song) to `render.wav`
# OpenMPC 3000 — Akai MPC Renaissance Quick Reference

## 1. Transport & Recording

| Function | MPC Renaissance Button | PC Key |
| :--- | :--- | :--- |
| **Play / Pause** | **PLAY** | `Spacebar` |
| **Restart from Bar 1.1** | **PLAY START** | — |
| **Stop & Disarm** | **STOP** | — |
| **Move Bar Back / Forward** | **START / END** (`<` / `>`) | — |
| **Wipe & Record from Bar 1.1** | Hold **REC** + **PLAY START** | — |
| **Punch-In Record** | Hold **REC** + **PLAY** | — |
| **Overdub (Layer Notes)** | Hold **OVERDUB** + **PLAY** | — |
| **Metronome Click ON / OFF** | **Button `0x46`** | — |
| **Cycle Timing Correct** | — | `T` |
| **Erase Active Pad Notes** | **ERASE** | `X` |
| **Full Level (Velocity 127)** | **FULL LEVEL** | — |

## 2. Pads, Banks & Performance

| Function | MPC Renaissance Control | PC Key |
| :--- | :--- | :--- |
| **Trigger Pads 1–16** | **Pads 1–16** | `1–4`, `Q–R`, `A–F`, `7–0` |
| **Switch Pad Banks (A–D)** | **BANK A / B / C / D** | `Tab` |
| **Previous / Next Pad (01–64)** | — | `Page Up` / `Page Down` |
| **Load WAV to Active Pad** | **BROWSER** | `B` |
| **Note Repeat ON / OFF** *(Hold pad to roll)* | **NOTE REPEAT** | `F5` |
| **16 Levels (Off / Velocity / Tune)** | **16 LEVEL** | `V` |
| **Cycle Mute Group (Off / 1–4)** | — | `M` |
| **Pad Learn Mode** *(Saves `padmap.cfg`)* | — | `L` |

## 3. Q-Link Knobs & LCD Mixer
* **Q-Link 1:** Pad Tune (`-24` to `+24` st)
* **Q-Link 2:** Pad Decay (`5%` to `100%`)
* **Q-Link 3:** Filter Cutoff (`0%` to `100%`)
* **Q-Link 4:** Filter Resonance (`0%` to `100%`)
* **Q-Link 8:** Pad Volume (`0%` to `100%`)
* **Q-Link 13:** Global Tempo (`40` to `240` BPM)
* **Q-Link 14:** Global Swing (`50%` to `75%`)
* **LCD Cursor Left / Right:** Highlight parameter (`BPM | TC | SWG | VOL | PAN` / `TUN | DEC | CUT | RES | MG`)
* **LCD Cursor Up / Down or Data Dial:** Adjust highlighted value

## 4. Sample Trim & Auto-Chop

| Function | MPC Renaissance / Mouse | PC Key |
| :--- | :--- | :--- |
| **Open Waveform Trim** | **SAMPLE EDIT** | `J` |
| **Set Start / End Point** | **Left-Click / Right-Click** on waveform | — |
| **Nudge Start (+5%) / End (-5%)** | — | `Z` / `C` |
| **Reverse / Invert Audio** | — | `I` |
| **16-Slice Auto-Chop** | **SAMPLE EDIT** *(2nd press)* | `U` |

## 5. Step Sequencer (8-Track Matrix)

| Function | MPC Renaissance / Mouse | PC Key |
| :--- | :--- | :--- |
| **Toggle Step Sequencer** | **STEP SEQ** | `G` |
| **Toggle Step ON / OFF** | **Hit Pad 1–16** or **Click Step** | — |
| **Switch Bar 1 / Bar 2** | start  <<  >>  end   buttons on transport   — | `N` |
| **Decrease / Increase Velocity** | — | `[` / `]` |
| **16-Level Velocity Ramp** | — | `Y` |

## 6. Sequences, Song Mode & Menus

| Function | MPC Renaissance Button | PC Key |
| :--- | :--- | :--- |
| **Previous Sequence (1–8)** | **F1** | `,` |
| **Next Sequence (1–8)** | **F2** | `.` |
| **Toggle Song Mode (Loop / Chain)** | **F3** | `H` |
| **Copy Sequence to Next Slot** | **F4** | `;` |
| **Open MIDI Menu** | **F6** | `F6` |

## 7. Save, Load & Export (PC Keys)
* `=` / `-` : Save / Load all 64 pads & waveforms (`kit.mpc3`)
* `K` / `O` : Save / Load all 8 sequences & mix (`beat.mpc3`)
* `P` : Bounce active sequence (or full Song) to `render.wav`


