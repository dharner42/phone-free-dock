# Phone-Free Dock

A sleek 3D-printed wall dock for an **iPhone 16** that turns time away from your phone into a game.
- **One seamless body** with soft, rounded edges and no screws on show. The phone drops in between wedge-shaped side rails, above a front lip with a thumb scoop.
- **Charging:** a magnetic Qi2 puck sits flush in the back plate.
- **Timer:** a small OLED behind a chamfered window counts how long the phone stays there today.
- **Fits a 146 mm printer:** the body is 87 × 145 × 27 mm and prints **standing on its base** with no supports.
- **Hidden parts:** the electronics sit behind a recessed rear cover that the wall holds in place, and the puck's cable runs down a channel on the back.
- **Daily reset:** the count resets at **local midnight**. The dock remembers yesterday's total and keeps a **streak** of days that hit your goal (4 h by default).
- **Version 2:** put a dock in every room. Docks on the same Wi-Fi share one daily total, so you get credit wherever you hang the phone.

![Phone-Free Dock](cad/out/renders/iso_no_phone.png)

```
cad/dock.py              parametric CadQuery model (edit sizes at the top, run it)
cad/build_preview.py     regenerates preview/models.js for the 3D viewer
cad/out/*.stl            ready-to-print: dock_body.stl (upright), dock_rear_cover.stl
cad/out/*.step           editable solids for Fusion 360 / Onshape / FreeCAD
cad/out/renders/*.png    preview images
firmware/PhoneDock/      Arduino sketch folder (also used by PlatformIO)
firmware/test/           native unit tests for the timer logic
docs/Phone-Free-Dock-Build-Guide.pdf   step-by-step build and setup guide (start here)
docs/guide/              source of the guide (HTML)
docs/parts-list.md       what to buy, with Amazon links (about $50 per dock)
docs/wiring.md           six wires, with a pin table
docs/assembly.md         printing, assembly and bench test
preview/index.html       interactive 3D viewer (serve the folder with any local web server)
```

### Rebuilding the model
```bash
pip install cadquery trimesh
```
```bash
cd cad && python3 dock.py && python3 build_preview.py
```

## How it works
| Piece | Job |
|---|---|
| Wedge side rails + front lip | The phone drops in from above and can't slide sideways or tip out |
| Lever microswitch under the ledge | The phone's weight presses it, which means docked |
| ESP32 (C3 SuperMini or DevKit) | Debounces the switch, counts time, gets the time over Wi-Fi (NTP), saves progress to flash |
| 0.96" OLED | Shows today's HH:MM:SS, progress to your goal, yesterday's total and the streak |
| Qi2 puck | Charges the phone. Its magnets also hold the phone, and the puck sits 2 mm low so the magnets pull the phone down onto the switch |

**Rules the firmware follows**
- **Bumps are ignored.** Time only starts counting after the phone has sat on the dock for 3 s, and those 3 s are then added.
- **Midnight reset.** When the local date changes, today's total becomes "yesterday". The streak goes up if you met the goal, and otherwise it resets to 0.
- **Power cuts.** The total is saved every minute and on every undock, so a power cut costs at most a minute.
- **No internet yet.** Time is still counted and is added to today once the clock syncs.
- **Screen.** It is bright for 30 s after anything changes, then dims, and it is off from 23:00 to 07:00 unless you dock or undock. You can change all of this in `config.h`.

## Version 2: several docks
- Set `MULTI_DOCK 1` in `config.h`. It is already on, and a lone dock works fine with it on. Give each dock its own `DOCK_NAME`.
- Every dock broadcasts its state on UDP port 4210 every 5 s and on every change.
- Only the dock holding the phone adds time. Every dock adopts the largest total it hears for the same day, so all screens show the house-wide number.
- The count is the **time the phone spent in *any* dock**, never a double count.
- Docks without the phone show where it is, for example "● Kitchen".
- There is no hub or server, and a rebooted dock catches up from its peers.

## Flashing the firmware
### Arduino IDE
1. Install the **esp32 by Espressif** board package (version 3.x) from Boards Manager.
2. Install these libraries: **Adafruit SSD1306**, **Adafruit GFX** and **WiFiManager** by tzapu.
3. Open `firmware/PhoneDock/PhoneDock.ino`. All the code is in the `.cpp` files in the same folder.
4. Edit `config.h`: `TZ_INFO` (your time zone), `DOCK_NAME` and `DAILY_GOAL_SEC`.
5. Choose the board:
   - For the SuperMini, use **ESP32C3 Dev Module** with **USB CDC On Boot: Enabled**.
   - For the classic board, use **ESP32 Dev Module**.
6. Upload.

### PlatformIO
```bash
cd firmware && pio run -e esp32c3 -t upload
```

### First boot
The dock opens a Wi-Fi network called **PhoneDock-Setup**. Join it from your phone and pick your home network. The credentials are saved.

## Tests
```bash
cd firmware/test && g++ -std=c++17 -I../PhoneDock test_logic.cpp ../PhoneDock/dock_logic.cpp -o t && ./t
```
The tests cover counting and the 3 s settle, the midnight reset, streaks, skipped days, time before the clock syncs, restoring after a power cut, and two docks sharing one total.
