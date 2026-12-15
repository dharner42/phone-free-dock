# Parts list (one dock)

| # | Part | Recommended / spec | Qty | Approx. USD |
|---|------|--------------------|-----|-------------|
| 1 | Qi2 15 W magnetic charging puck | **Inland (Micro Center) 15W Magnetic Qi2 charger**: 58.3 mm Ø × 7.0 mm. Alternatives: Sandberg Qi2 15W ($23), Ventev Qi2 15W ($30). Any puck with a USB-C plug works; set `PUCK_D`/`PUCK_T` in `cad/dock.py`. | 1 | $20 |
| 2 | ESP32 board | **ESP32-C3 SuperMini** (USB-C, 22 × 18 mm) *or* classic ESP32-DevKitC (USB-C) | 1 | $4–8 |
| 3 | OLED display | 0.96" SSD1306 128×64, **I²C** (4-pin: GND VCC SCL SDA), address 0x3C | 1 | $4 |
| 4 | Microswitch | Lever microswitch, 20 × 10 × 6.4 mm (KW11-3Z / Omron SS-5GL size), straight lever, **no roller** | 1 | $1 |
| 5 | Power supply | USB-C wall charger, **dual port, ≥ 20 W on the puck port** (Qi2 15 W needs a 20 W PD source) | 1 | $12 |
| 6 | Cables | Short USB-C → USB-C (or -A) cable for the ESP32. The puck has its own cable. | 1 | $4 |
| 7 | Wire | 4 Dupont female–female jumpers (OLED) + 2 jumpers or 26 AWG wire (switch) | 6 | $2 |
| 8 | Screws | 2 × M2 × 10 mm + nuts (switch). The body itself has no visible screws. | 2 | $1 |
| 9 | Wall fixings | 2 × #6 (3.5 mm) pan-head screws + anchors, *or* 2 large Command strips | 2 | $2 |
| 10 | Filament | PETG or matte PLA, about 60 g | | $2 |
| 11 | Optional | Double-sided foam tape (ESP32), hot glue (OLED, puck), a 26 × 13 mm piece of 1 mm smoked acrylic behind the OLED window for a glossy finish | | |

**Total: about $50 per dock** (about $55 if you need the power supply).

### Tools
3D printer with at least 145 mm of build height (the body prints standing up: 84 × 25 mm footprint, 143 mm tall), small Phillips screwdriver, USB-C data cable for flashing. A soldering iron is helpful but optional: the C3 SuperMini usually ships with loose headers, and you can use Dupont jumpers on soldered headers.

### For Version 2
Build another identical dock for each room, with a different `DOCK_NAME`. No hub is needed.
