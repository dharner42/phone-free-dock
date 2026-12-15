# Printing and assembly

## 1. Print
| File | Orientation | Supports | Notes |
|---|---|---|---|
| `cad/out/dock_body.stl` | **Standing on its base**, as exported (87 × 27 mm footprint, 145 mm tall) | None | Add a 5 mm brim, because the part is tall and narrow. 0.2 mm layers, 3 walls, 20 % infill, PETG or matte PLA. Turn on bridging: the bay ceiling, OLED window and cable slot are short bridges (25 mm or less). |
| `cad/out/dock_rear_cover.stl` | Flat | None | |

For the best look:
- Use a matte filament: warm white, charcoal or sage.
- Use a seam setting of "aligned" or "back", so the seam lands on the wall side.
- Use 0.12–0.16 mm layers if you want the rounded edges smoother.

Before printing, measure your puck, your phone in its case and your switch, and edit the parameters at the top of `cad/dock.py`:
- `PUCK_D` and `PUCK_T`: puck diameter and thickness. The pocket is flush.
- `CASE_EXTRA`: case thickness (default 2.8 mm, for a 2.8 mm MagSafe case). The phone pocket is the case plus `SIDE_CLEAR` (1.25 mm per side) and `FRONT_CLEAR` (1.5 mm).
- `RAIL_H` and `RAIL_SLOPE`: the side rails are 34 mm tall at the wall and slope down to 16 mm at the front. They stay below the iPhone's side buttons and Camera Control, but check this on your phone.
- `MAGSAFE_FROM_BOTTOM`: distance from the bottom edge of the bare phone to the centre of the MagSafe ring. **Check this on your phone.** Snap the puck onto the back of the phone and measure. The puck sits 2 mm low on purpose (`MAGSAFE_BIAS`), so the magnets pull the phone *down* onto the switch.
- The back plate ends 3 mm above the puck. If you raise the puck, the print gets taller: keep it within your printer's height.

Re-export after changing anything:
```bash
cd cad && python3 dock.py
```

## 2. Assemble
To dock the phone, lower it from above between the side rails until it sits on the ledge. The rail returns and the 12 mm front lip keep it from tipping forward. Lift it straight up to take it out.

1. **Puck.**
   - Feed the puck's USB-C plug through the slot below the round pocket, from the front to the back.
   - Run the cable down the channel on the back into the electronics bay.
   - Press the puck into the pocket, face out, with the cable pointing down. A dab of hot glue or a ring of thin VHB tape keeps it in place.
2. **Switch.**
   - From the back, bolt the microswitch to the vertical rib inside the bay with 2 × M2 screws. The lever goes up through the slot in the ledge.
   - The mounting holes are slots. Slide the switch up or down until the lever sticks up about 2 mm above the ledge.
   - Check the action: the phone should click it when you set it down, and a light tap should not.
3. **OLED.** Seat the OLED in the square rebate behind the window, glass facing out, and hot-glue the PCB corners. For a glossy finish, put a small piece of smoked acrylic in front of it first.
4. **Wiring.** Wire the switch and OLED to the ESP32 as shown in `wiring.md`. Stick the ESP32 inside the bay with foam tape, with its USB-C port near the cable exit at the bottom.
5. **Power.**
   - The power cable comes in through the notch at the bottom back.
   - The ESP32 and the puck both connect to a dual-port USB-C charger (20 W or more on the puck's port).
6. **Rear cover.** Flash the firmware (see README), test it, then press the rear cover into its recess. Small bumps hold it in place, and the wall keeps it there once the dock is hung.
7. **Wall.**
   - Hang the dock on 2 × #6 screws set **74 mm** apart, level. The keyholes are hidden beside the puck.
   - Leave the screw heads about 3 mm proud of the wall.
   - Alternatively, use Command strips on the flat back, above the cover.

## 3. Bench test (before closing it up)
- [ ] Power on. The splash screen appears, then "WiFi: PhoneDock-Setup".
- [ ] Join **PhoneDock-Setup** from your phone and choose your home Wi-Fi. The footer then shows yesterday's time and your streak.
- [ ] Press the lever. "..." appears, and after 3 s it shows "● DOCKED" and the timer counts.
- [ ] Release the lever. The timer stops.
- [ ] Unplug for 10 s and plug back in. Today's time is restored (within about a minute).
- [ ] Optional midnight test: temporarily set `TZ_INFO` so local midnight is a few minutes away, flash, and watch the reset. Then set it back.
- [ ] Put the phone on the dock and check that it charges, with the charging chime and the battery icon.
