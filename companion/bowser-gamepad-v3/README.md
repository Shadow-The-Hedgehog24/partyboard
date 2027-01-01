# Bowser GamePad v3 — Live 3D View Fork (Ultimate Mario Party 4)

The Wii U GamePad-inspired **Live 3D Board & Bowser-POV** fork of the Bowser Companion App for Ultimate Mario Party 4.

## What's New in v3 (Live 3D Fork)
- **46 Real Extracted Game Boards (MP1–MP7)**:
  - **25 True 3D HSF Boards** (MP4 `w01`–`w06`, MP5 `w61`–`w67`, MP6 `w81`–`w86`, MP7 `w71`–`w76`) with 383,545 triangles and 1,427 decoded GameCube GX textures.
  - **21 HD 3D-Projected Picture Boards** (MP1 `w41`–`w48`, MP2 `w51`–`w56`, MP3 `w31`–`w37`) aligned pixel-for-pixel with the real 3D space table using `CAM1` / MP3 projection.
  - Baked `overhead.png` preview for every board as an instant fallback for non-WebGL2 devices.
- **60fps Pure Vanilla WebGL2 Live 3D Camera (`web/live3d.js`)**:
  - Watch all 4 heroes walk smoothly across the real 3D board with their **real extracted SGI character portraits**, jump in an arc to smack spinning 3D Dice Blocks, burst with sparks & floating roll numbers, and chase the rotating 3D Star!
  - Place **secret Bowser Traps**, Toll Kid, Star Shuffle, and Goomba Hop directly on the 3D board via mouse click, touch, or controller Left Stick/D-Pad + A!
  - **5 Live Camera Modes** (cycle with **Y** on controller or toolbar pills; orbit/tilt with Right Stick or mouse/touch drag):
    1. **Live Overhead** — crisp top-down overview of the entire real board
    2. **Follow Hero** — tracks the active rolling & walking hero
    3. **Bowser Cam** — tracks King Bowser's patrol
    4. **Free Orbit** — 360° drag/pinch/right-stick orbit + zoom + pan
    5. **Minigame POV** — switches smoothly into Bowser's 3D perspective arena view when live minigame telemetry arrives
  - **1-Click Toggle** between **Live 3D** and **Classic Tactical 2D** (zero v2 features lost!).
- **Read-Only `"BTL1"` 512-Byte Telemetry Protocol**:
  - Completely separate from `BowserModeWork` (`0x00`–`0xDC`), zero save-file impact.
  - Auto-discovered in Dolphin MEM1 by `core/dolphin_link.py` and streamed at 30–60Hz over WebSocket.
  - Drop-in C patch for `marioparty4-agy` included in `docs/btl1_telemetry_patch.h` and `docs/btl1_telemetry_patch.c`.
- **Upgraded Live 3D Practice Mode**:
  - Switch between ALL 46 real extracted MP1–MP7 boards on the fly right from the toolbar!
  - Full animated heroes hitting spinning 3D dice blocks, walking real board paths, Bowser turns, and Minigame POV simulation — no Dolphin required.

## Quick Launch
- **Linux / Steam Deck**: Double-click `linux/Bowser-GamePad-v3.desktop` (or run `./linux/install-linux.sh` to add Desktop & Menu icons, or `./linux/launch-linux.sh --mock` for Practice Mode).
- **Windows 11**: Double-click `windows\Bowser GamePad v3.bat` (or run `windows\Install Desktop Icon.bat` for Desktop shortcuts).
- **Dual-Screen PC / iPad / Phone / Online**: Open `http://localhost:8765`, LAN IP, or use the Host Panel's **Host Online** QR code + 4-digit Room PIN.

## Re-Extracting Board 3D Assets
```bash
python3 tools/extract_board_3d.py
```
Runs pure Python 3 stdlib (zero pip dependencies) and extracts all 46 boards in ~8 seconds.

## Automated Tests
```bash
python3 tests/test_suite.py
```
