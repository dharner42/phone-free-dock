# Parts list (one dock)

Every part links to a specific Amazon listing. Commodity items (cable, jumpers, screws, anchors, filament) link to an Amazon search, because any listing that matches the spec works. Prices are typical and change often.

| # | Part | What to buy | Qty | Approx. USD |
|---|------|-------------|-----|-------------|
| 1 | Qi2 15 W magnetic charging puck | **[ESR HaloLock Qi2 Mini Wireless Charger, 15 W (black)](https://www.amazon.com/dp/B0CXDBBCQY)**: 58.6 mm Ø × 6.4 mm, fixed reinforced cable ending in USB-C. The dock's pocket is sized for it. To use the [Anker MagGo Qi2 pad](https://www.amazon.com/dp/B0CMH2JVMM) (60 × 12 mm) instead, set `PUCK_D = 60.0`, `PUCK_T = 12.0` in `cad/dock.py`. | 1 | $18–25 |
| 2 | ESP32 board | **[FORIOT ESP32-C3 SuperMini, 3-pack](https://www.amazon.com/dp/B0H5WJJ3ZJ)** (USB-C, 22 × 18 mm). The spares are for more docks. | 1 | $4 each |
| 3 | OLED display | **[Haldzemo 0.96" SSD1306 I²C OLED, 2-pack](https://www.amazon.com/dp/B0DXVWCZMZ)**: 128×64, 4 pins (GND VCC SCL SDA), address 0x3C. Avoid 7-pin SPI and SH1106 versions. | 1 | $5 each |
| 4 | Microswitch | **[KW11-3Z lever microswitch, "3P With Handle", 10-pack](https://www.amazon.com/dp/B0B34FFL32)**: 20 × 10 × 6.4 mm, straight lever, **no roller** | 1 | $1 each |
| 5 | Power supply | **[35 W dual USB-C PD wall charger, 2-pack](https://www.amazon.com/dp/B0BN36H14M)**. Qi2 15 W needs **≥ 20 W PD** on the puck's port. The second port powers the ESP32. | 1 | $8 each |
| 6 | Cable | [USB-C to USB-C **data** cable, about 1 m](https://www.amazon.com/s?k=short+USB+C+to+USB+C+data+cable+3ft), for the ESP32 and for flashing. The puck has its own cable. | 1 | $5 |
| 7 | Wire | [Dupont female–female jumpers, 10 cm](https://www.amazon.com/s?k=dupont+jumper+wires+female+to+female+10cm): 4 for the OLED and 2 for the switch | 6 | $2 |
| 8 | Screws | [M2 × 10 mm screws + nuts (assortment kit)](https://www.amazon.com/s?k=M2+screw+nut+assortment+kit+stainless), for the switch. The body itself has no visible screws. | 2 | $1 |
| 9 | Wall fixings | [#6 (3.5 mm) pan-head screws + anchors](https://www.amazon.com/s?k=%236+drywall+anchors+with+screws), *or* 2 large Command strips | 2 | $2 |
| 10 | Filament | [PETG or matte PLA, 1.75 mm](https://www.amazon.com/s?k=PETG+filament+1.75mm+1kg), about 65 g | | $2 |
| 11 | Optional | [Thin VHB tape](https://www.amazon.com/s?k=VHB+double+sided+mounting+tape+thin) or hot glue (puck, OLED), foam tape (ESP32), a 26 × 13 mm piece of 1 mm smoked acrylic behind the OLED window | | |

**Total: about $50 per dock.** The multi-packs cost about $95 up front and cover two to three docks.

### Phone and case
The dock is sized for an **iPhone 16 in a 2.8 mm MagSafe case** (`CASE_EXTRA = 2.8`, which gives 77.2 × 13.4 mm with the case). A MagSafe case has its own magnet ring, so the puck charges and holds the phone through it. The case's 1 mm camera bezel sits above the top of the back plate, so it doesn't touch. If the case sides are thinner than the back, the phone has a little side play. That is fine, or you can lower `CASE_EXTRA` to tighten it.

### Tools
3D printer with at least 146 mm of build height (the body prints standing up: 87 × 27 mm footprint, 145 mm tall), small Phillips screwdriver, USB-C data cable for flashing. A soldering iron is helpful but optional: the C3 SuperMini usually ships with loose headers, and you can use Dupont jumpers on soldered headers.

### For Version 2
Build another identical dock for each room, with a different `DOCK_NAME`. No hub is needed.
