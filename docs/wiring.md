# Wiring

Only six wires go to the ESP32: four for the OLED and two for the switch. The puck is **not** wired to the ESP32 and plugs straight into the wall charger.

```
                 ┌──────────────────────┐
  USB-C ────────▶│  ESP32-C3 SuperMini  │
 (5 V from wall) │                      │
                 │ 3V3 ───────────────────────── OLED VCC
                 │ GND ──────────┬─────────────── OLED GND
                 │ GPIO5 (SDA) ──┼─────────────── OLED SDA
                 │ GPIO6 (SCL) ──┼─────────────── OLED SCL
                 │               │
                 │ GPIO4 ────────┼──── NO ┐
                 │               └──── COM┘ microswitch
                 └──────────────────────┘     (NC unused)

  Qi2 puck ─── its own cable ───▶ 2nd port of the wall charger
```

| Signal | ESP32-C3 SuperMini | ESP32 DevKit | Goes to |
|---|---|---|---|
| Switch | GPIO 4 | GPIO 27 | Microswitch **NO** terminal |
| Switch ground | GND | GND | Microswitch **COM** terminal |
| I²C SDA | GPIO 5 | GPIO 21 | OLED SDA |
| I²C SCL | GPIO 6 | GPIO 22 | OLED SCL |
| OLED power | 3V3 | 3V3 | OLED VCC |
| Ground | GND | GND | OLED GND |

The switch uses the ESP32's internal pull-up. With the phone docked, the lever is pressed, NO closes to COM and the pin reads LOW. You can change the pins in `firmware/PhoneDock/config.h`.

> **One GND pin:** the ESP32-C3 SuperMini has a single GND pin, so splice the switch's C wire to the OLED's GND wire (solder both to the pin, or twist, solder and heat-shrink them), or use a female Y-splitter jumper.

> The microswitch terminals are usually labelled **C** (common), **NO** (normally open) and **NC** (normally closed). Use **C** and **NO**.
