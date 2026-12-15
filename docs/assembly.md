# Printing and assembly

## 1. Print
| File | Orientation | Supports | Notes |
|---|---|---|---|
| `cad/out/dock_body.stl` (96 × 143 × 24 mm, fits a 146 mm bed) | Flat back on the bed, as exported, rotated 90° if your slicer wants it | None | 0.2 mm layers, 3 walls, 20 % infill, PETG or PLA |
| `cad/out/dock_faceplate.stl` | Face down, as exported | None | Use a textured sheet for a nice finish |

Before printing, measure your puck, your phone in its case and your switch, and adjust the parameters at the top of `cad/dock.scad` if needed:
- `puck_d` and `puck_t`: puck diameter and thickness. The pocket is flush.
- `case_extra`: case thickness. The phone gap is 14 mm, which fits cases up to about 5 mm thick. The side rails sit `rail_clear` (1.5 mm) outside the case on each side, which gives 78 mm between the rails for the default case. If your case is wider, raise `case_extra` or `rail_clear`.
- `rail_h`: side-rail height above the ledge, default 35 mm. It stays below the iPhone's side buttons and Camera Control. Check this on your phone and lower it if a rail reaches a button.
- `magsafe_from_bottom`: distance from the bottom edge of the bare phone to the centre of the MagSafe ring. **Check this on your phone.** Hold the puck on the back until it snaps into place, then measure from the bottom edge to the puck centre. The puck sits 2 mm low on purpose (`magsafe_bias`), so the magnets pull the phone *down* onto the switch. The back plate ends 3 mm above the puck, so it is about 143 mm tall. If the puck moves higher, the print gets taller: keep `top_y` within your bed.

Re-export after changing anything:
```bash
openscad -D 'part="body"' -o cad/out/dock_body.stl cad/dock.scad
```
```bash
openscad -D 'part="faceplate"' -o cad/out/dock_faceplate.stl cad/dock.scad
```

## 2. Assemble
To dock the phone, lower it from above, between the side rails, until it sits on the ledge. The small inward lips at the front of the rails and the 12 mm front lip keep it from tipping forward. To take it out, lift it straight up.

1. **Puck.** Press the puck into the round pocket face-out, with its cable pointing down along the groove. To get it out later, push it from the cable groove. Feed the plug end through the rectangular slot in the ledge into the bay. A dab of hot glue or a ring of thin VHB tape keeps it in place.
2. **Switch.**
   - Bolt the microswitch to the inside of the vertical rib under the ledge with 2 × M2 screws. The lever goes up through the narrow slot.
   - The mounting holes are slots. Slide the switch up or down until the lever sticks up about 2 mm above the ledge.
   - Check the action: the phone should click it when you set it down, and a light tap should not.
3. **Wiring.** Wire the switch and OLED to the ESP32 as shown in `wiring.md`.
4. **ESP32.** Stick the ESP32 to the back wall of the bay with foam tape. Put its USB-C port toward the cable exit at the bottom right.
5. **OLED.** Seat the OLED in the square rebate behind the faceplate window, glass facing out, and hot-glue the PCB corners.
6. **Faceplate.** Flash the firmware (see README), test it, then screw the faceplate on with 4 × M2 × 8 mm screws.
7. **Wall.**
   - Hang the dock on 2 × #6 screws set **78 mm** apart, level. The keyholes sit on either side of the puck. The screw heads should stand about 3 mm proud of the wall.
   - Set the dock near an outlet, because both cables exit at the bottom against the wall.
   - Alternatively, use Command strips on the flat back.

## 3. Bench test (before closing it up)
- [ ] Power on. The splash screen appears, then "WiFi: PhoneDock-Setup".
- [ ] Join **PhoneDock-Setup** from your phone and choose your home Wi-Fi. The footer then shows yesterday's time and your streak.
- [ ] Press the lever. "..." appears, and after 3 s it shows "● DOCKED" and the timer counts.
- [ ] Release the lever. The timer stops.
- [ ] Unplug for 10 s and plug back in. Today's time is restored (within about a minute).
- [ ] Optional midnight test: temporarily set `TZ_INFO` so local midnight is a few minutes away, flash, and watch the reset. Then set it back.
- [ ] Put the phone on the dock and check that it charges, with the charging chime and the battery icon.
