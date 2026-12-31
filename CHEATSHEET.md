# OpenMPC3000 Standalone — Custom MPC Renaissance Cheatsheet

## 1. Main Screen & Live Performance
* **Pads A01–D16:** Hit pads (`BANK A–D` buttons switch banks; `TAB` on keyboard).
* **Transport:** `PLAY`, `PLAY START` (from 1.1), `STOP`, `REC`, `OVERDUB` (synced to faceplate LEDs; `SPACE` on keyboard).
* **Navigation:** `CURSOR ▲ / ▼ / ◄ / ►` moves across `BPM`, `TC`, `SWG`, `VOL`, `PAN`, `TUN`, `DEC`, `CUT`, `RES`, `MG`; `DATA WHEEL` adjusts value.
* **Q-Link Knobs (Bank 1):** `Q1` Tune | `Q2` Decay | `Q3` Cutoff | `Q4` Resonance | `VOLUME` Pad Level.
* **Q-Link Automation (`[Q-AUTO]`):**
  * Press **`AFTER / ASSIGN`** (or **`Q`** key) to toggle **Q-Link Auto Write** (`[Q-AUTO]`).
  * Hit **`PLAY`** and sweep `Q1–Q4`, `VOL`, or `PAN` to record per-pad automation.
  * Hold **`SHIFT` + `ERASE`** (`0x09`) to clear Q-Link automation for the active pad (plain **`ERASE`** clears pad notes).

## 2. Unified Polyrhythmic Grid Sequencer (`STEP SEQ` / `G` Key)
* **One Pad = One Independent Track:** Up to **64 steps (4 bars)** per pad with independent wrap lengths and playheads.
* **Navigate Grid:** `CURSOR ▲ / ▼` selects Track (`01–16`); `CURSOR ◄ / ►` moves across Steps `01–64` (auto-paging `PG 1/4` to `4/4`).
* **Stretch Track Length (`1–64` steps):** Turn **`Q-Link 1`**, hold **`SHIFT` + `DATA WHEEL`**, or press **`[` / `]`** on keyboard.
* **Program & Mute:** Press **`ENTER / SAVE` (`0x6F`)** (or `Enter` / Left-Click) to toggle step; turn **`DATA WHEEL`** to adjust step velocity; hold **`SHIFT` + Tap Pad** (or **`M`** key) to mute/unmute track.

## 3. Live Sampler & Manual 8-Field Sample Editor
* **Live Sampler:** Press **`SHIFT` + `SAMPLE EDIT` (`TRIM/CHOP`)** → `REC` to arm/record → `STOP` to capture into `samples/` and jump straight into Sample Edit.
* **Sample Editor (`SAMPLE EDIT` / `J` Key):**
  * `CURSOR ◄ / ►`: Select **`ST`** (Start %), **`EN`** (End %), **`ZM`** (Zoom 1X–8X), **`RV`** (Reverse), **`NORM`** (0 dB Normalize), **`TRNC`** (Truncate), **`SAVE`** (Name & Export `.wav`), **`CH:16`** (2/4/8/16 Slice Count).
  * **Direct Knobs:** `Q1` Start | `Q2` End | `Q3` Zoom | `Q4` Slice Count.
  * **Assign to Any Pad:** Hold **`SHIFT` + Tap Target Pad** to copy the trimmed slice onto that pad.
  * **Execute Chop:** Select **`CH:2/4/8/16`** and press **`ENTER / SAVE` (`0x6F`)** or **`NOTE REPEAT`**.

## 4. Sandboxed File Browser & 12-Char Name Editor (`BROWSE` / `B` Key)
* **Workspace:** Locked safely to `~/OpenMPC3000/samples/` (`Drums`, `Chops`, `Kits`, `Beats`).
* **Browse & Preview:** `DATA WHEEL` / `CURSOR ▲ / ▼` scrolls; **`PLAY`** previews `.wav` without closing; **`ENTER / SAVE` (`0x6F`)** loads `.wav` or `.mpc3` (or opens `[DIR]`).
* **Name & Save Kits / Beats:** Inside `BROWSE`, press **`F1`** to name & save a **64-Pad Kit** (`samples/Kits/<NAME>.mpc3`) or **`F2`** to name & save a **Beat + Q-Link Automation** (`samples/Beats/<NAME>.mpc3`).
* **12-Char Name Editor Controls:** `DATA WHEEL` scrolls characters (`A–Z`, `0–9`, `_`, `-`, `SPACE`) | `CURSOR ◄ / ►` moves slot | `ERASE` clears char | `ENTER / SAVE` confirms (or type directly on keyboard).
