# Digital Pet Totoro — handheld hardware (Rev A)

A compact, Tamagotchi-style handheld for the Totoro digital pet: a 2.0" IPS
capacitive touchscreen, three buttons, a speaker, a step counter for walking the
pet, and a real-time clock so the pet keeps living while the screen is off. It
runs on three AAA cells in a 3D-printed case.

Status: **Rev A schematic and board done, not yet fabricated.** The schematic
passes ERC and the routed 4-layer board passes DRC with no errors. The items
under [Verify before ordering](#verify-before-ordering) must be checked against
the parts in hand before the first order.

## Decisions

| Area | Choice | Why |
|---|---|---|
| MCU | ESP32-S3-WROOM-1U-N16R8 (16 MB flash, 8 MB PSRAM) + stick-on flex antenna | Native USB, room for WAV audio, sprites and the TinyML gestures; pre-certified radio module. On a board this small every edge is next to the batteries, screen frame or ground plane, so the U.FL version with an antenna stuck inside the case wall replaces the PCB antenna. |
| Screen | BuyDisplay ER-TFT020-3 + ER-TPC020-3: 2.0" IPS, 240×320, ST7789, capacitive touch | Same 240×320 resolution as today, so the game's graphics carry over. Published datasheet, sold in single units. |
| Batteries | 3×AAA (alkaline or NiMH), Keystone 2479 holder on the back of the board | No lithium cell, so shipping and certification stay simple. |
| Power | Schottky OR of battery and USB, then a TPS63001 buck-boost to 3.3 V | Three AAA cells span ~4.8 V (fresh) to ~2.7 V (flat), crossing 3.3 V. |
| Clock | DS3231MZ, no backup cell | Same registers as the DS3231 the firmware already supports. VBAT is tied to GND, so the time is lost on a battery swap and the existing clock-setup screen asks for it again; this saves the coin cell and its holder. |
| Motion | LSM6DSL | Counts steps in hardware, so the ESP32 can sleep while the pet is walked. |
| Audio | MAX98357A I²S class-D amp + 8 Ω micro speaker | Plays WAV sound effects instead of square-wave tones. |
| USB | USB-C (HRO TYPE-C-31-M-12), native USB on the ESP32-S3 | Programming, serial and power; no USB-serial chip needed. |
| Assembly | JLCPCB PCBA, single-sided SMD | Every part except the battery holder is on the front. The holder is a two-pin through-hole part on the back, soldered by hand to avoid paying for double-sided assembly. |

## Block diagram

```mermaid
flowchart LR
  BAT[3xAAA] --> D1[Schottky]
  USB[USB-C VBUS] --> ESD[USBLC6 ESD] --> D2[Schottky]
  D1 --> VSYS
  D2 --> VSYS
  VSYS --> BB[TPS63001 buck-boost] --> V33[3V3]
  VSYS --> AMP[MAX98357A] --> SPK[Speaker]
  V33 --> MCU[ESP32-S3-WROOM-1]
  V33 --> LS[TPS22917 load switch] --> DISP[ER-TFT020-3 + touch]
  V33 --> RTC[DS3231MZ]
  V33 --> IMU[LSM6DSL]
  MCU -- SPI --> DISP
  MCU -- I2C bus 1 --> RTC
  MCU -- I2C bus 1 --> IMU
  MCU -- I2C bus 2 --> DISP
  MCU -- I2S --> AMP
  MCU -- USB D+/D- --> ESD
```

The touch controller has its own I²C bus, powered from the switched display
rail. Its bus can then be switched off with the screen, without the clock and
step-counter bus back-powering it.

## ESP32-S3 pin map

| GPIO | Net | Notes |
|---|---|---|
| 0 | BOOT | Boot button to GND, 10 kΩ pull-up |
| 1 / 2 | I2C_SDA / I2C_SCL | DS3231 (0x68), LSM6DSL (0x6A); 4.7 kΩ pull-ups to 3V3 |
| 4 | BAT_ADC | Battery ÷2 (1 MΩ / 1 MΩ, 100 nF), ADC1 |
| 5 / 6 / 7 | BTN_LEFT / BTN_HOME / BTN_RIGHT | Active low, 100 kΩ pull-ups; RTC GPIOs so they wake the chip |
| 8 / 13 | CTP_SDA / CTP_SCL | Touch controller bus; 4.7 kΩ pull-ups to DISP_3V3 |
| 9 | TFT_DC | |
| 10 | TFT_CS | |
| 11 / 12 | SPI_MOSI / SPI_SCK | Display is write-only, so no MISO |
| 14 | TFT_RST | |
| 15 | RTC_INT | DS3231 alarm, wakes from deep sleep |
| 16 / 17 | IMU_INT1 / IMU_INT2 | Step / tap / wrist-tilt events, wake from deep sleep |
| 18 | TOUCH_INT | Touch interrupt, wakes from deep sleep |
| 19 / 20 | USB_DM / USB_DP | Native USB |
| 21 | BL_PWM | Backlight dimming (low-side MOSFET) |
| 38 | CTP_RST | Touch controller reset |
| 39 / 40 / 41 | I2S_BCLK / I2S_LRCLK / I2S_DIN | MAX98357A |
| 42 | AMP_EN | MAX98357A SD_MODE; low = shutdown, high = left channel |
| 43 / 44 | UART_TX / UART_RX | Debug pads |
| 47 | DISP_PWR_EN | TPS22917 load switch for the display and touch |
| 48 | GPIO48 | Spare test pad |
| 3, 45, 46 | — | Strapping pins, left unconnected |
| 35–37 | — | Used by the octal PSRAM inside the N16R8 module |

## Power

- **Battery path:** holder → Schottky → VSYS. **USB path:** VBUS → Schottky →
  VSYS. The diodes stop USB from ever pushing current into non-rechargeable
  cells. There is no power switch: "off" is deep sleep, like a Tamagotchi.
- **3V3:** TPS63001 (fixed 3.3 V buck-boost, 1.8–5.5 V in), power-save mode on.
- **Display rail:** TPS22917 load switch. The firmware must drive the SPI and
  touch lines low before switching it off (the panel datasheet forbids driving
  inputs while unpowered).
- **Backlight:** three parallel LEDs, Vf 3.0–3.2 V, 45 mA typical. Fed from 3V3
  through 4.7 Ω (about 40 mA at Vf 3.1 V) and switched low-side by an AO3400A
  driven with PWM. Check the resistor against the real panel (see below).
- **Battery level:** BAT_ADC reads the cells through a 1 MΩ / 1 MΩ divider,
  which draws about 2 µA all the time.

### Power budget (estimates, to be measured on the first boards)

| State | 3V3 load | Battery current | Life on 3×AAA (~1000 mAh) |
|---|---|---|---|
| Playing, backlight full, sound on | ~110 mA | ~100 mA | ~8–10 h |
| Playing, backlight 50 % | ~85 mA | ~80 mA | ~10–12 h |
| Sleeping (screen off, step counting, clock running) | ~0.15 mA | ~0.15 mA | many months |

Sleep is dominated by the DS3231 (~0.1 mA) and the TPS63001's ~50 µA quiescent
current. The firmware needs a real deep-sleep mode for these numbers; today it
never sleeps.

## Mechanical concept

Target case: about **48 × 72 × 24 mm**, 3D printed. From front to back:

1. Front shell with the screen window and three button caps below it.
2. Screen + touch panel, 35 × 49 × 3.6 mm, glued or clipped into the front shell.
3. Board, 44 × 68 mm, 4 layers, components facing the screen with a 3.5 mm gap
   (the tallest part under the screen, the USB-C socket, is 3.3 mm). Below the
   screen: the three buttons. Two M2 holes in the bottom corners.
4. 3×AAA holder on the back of the board (38 × 53 mm footprint, about 13 mm tall).
5. Back shell with a screwed battery door. Toy safety rules (EN 71 / ASTM F963)
   require screw-secured battery compartments for young children.

The flex antenna sticks to the inside of the top case wall, beside the USB-C
opening, clear of the batteries and the screen's metal frame. Its cable plugs
into the module's U.FL socket.

### Case files

`case/totoro_case.scad` is a parametric OpenSCAD model built from the board's
coordinates; `case/stl/` holds the exported parts:

| Part | Print | Notes |
|---|---|---|
| `totoro-front.stl` | Front face down | Screen window with a chamfer, button guides, two M2 bosses for the board, USB-C slot in the top wall |
| `totoro-back.stl` | Back face down | Battery bay, speaker pocket and grille, the screw columns |
| `totoro-door.stl` | Outside face down | Top hook plus one screw |
| `totoro-caps.stl` | Flange down | Three button caps |

Hardware: 2 × M2×18 self-tapping pan-head screws (back shell → board →
front bosses), 1 × M2×5 for the door, a 1511 micro speaker (15 × 11 × 3.5 mm,
8 Ω 1 W) glued into its pocket, and a stick-on 2.4 GHz flex antenna with a U.FL
lead. Order the board at **1.0 mm** thickness; the case assumes it.

Regenerate the STLs with
`openscad -D 'part="front"' -o case/stl/totoro-front.stl case/totoro_case.scad`
(and `back`, `door`, `caps`).

## Verify before ordering

- [ ] Order the ER-TFT020-3 + ER-TPC020-3 and confirm the flex cables' contact
      side and the touch controller IC (needed for the firmware driver).
      Prefer dual-contact 0.5 mm ZIF connectors, which work with either side.
- [ ] Measure the backlight Vf on the real panel and pick the series resistor.
- [ ] Re-check JLCPCB stock at order time (checked 2026-12-22; the Keystone
      2479 holder had only 73 in stock, Digi-Key and Mouser also carry it).
- [ ] In JLC's placement preview, check the rotation of every part, especially
      the USB-C socket, the SOT-23 parts and the ESP32 module; KiCad's zero
      rotation doesn't always match JLC's.
- [ ] Print the case and check the screen window position and the holder
      height (`VIEW_TOP`, `VIEW` and `HOLDER_H` in the model) against the real
      parts.
- [ ] Check Wi-Fi / BLE range with the flex antenna on the top wall.

## Firmware

`pio run -e totoro-rev-a` in `GameBase/` builds the game for this board; the
pin map is in `GameBase/src/Board.h`. It compiles but has not run on a board
yet.

Done in the first pass:

- [x] ESP32-S3 environment (16 MB flash, 8 MB octal PSRAM, native USB serial).
- [x] ST7789 with IPS colour inversion, through upstream TFT_eSPI 2.5 (the
      vendored 2.4.2 copy predates the S3). Display rail and backlight on at
      boot.
- [x] Capacitive touch through the FT6206 driver on its own I²C bus, with
      controller reset. Assumes an FT6x36-family controller; the axis flips in
      `main.cpp` may need setting once the panel is in hand.
- [x] Sound: the existing note queue plays square waves through the I²S
      amplifier instead of `tone()`.
- [x] DS3231 clock (`PET_USE_RTC=1`). With no backup cell it loses the time on
      a battery swap, and the setup screen asks again.

Still to do:

- [ ] WAV sound effects.
- [ ] Deep sleep with wake on buttons, touch, step events and RTC alarm.
- [ ] Battery level from BAT_ADC and a low-battery icon.
- [ ] Step counting from the LSM6DSL to walk the pet.
- [ ] Backlight dimming on BL_PWM.
- [ ] A gesture build for the capacitive panel (the current model was trained
      on the resistive panel).

## Design files

Everything is generated by scripts, so a change to the part table flows
through to the board and the order files:

| File | What it does |
|---|---|
| `tools/parts.py` | The part table: every part, its nets, MPN and LCSC number |
| `tools/gen_schematic.py` | Writes `totoro-rev-a/totoro-rev-a.kicad_sch` from the table |
| `tools/gen_pcb.py` | Places the footprints, draws the outline and the GND / 3V3 planes, sets the net classes |
| `tools/route.py` | Autoroutes with [Freerouting](https://github.com/freerouting/freerouting) 2.0, retrying until every connection is made |
| `tools/export_jlc.py` | Writes `totoro-rev-a/jlcpcb/`: `gerbers.zip`, `bom.csv`, `cpl.csv` |

With KiCad 8 and Java 21 installed:

```bash
cd hardware
python3 tools/gen_schematic.py
kicad-cli sch erc totoro-rev-a/totoro-rev-a.kicad_sch
python3 tools/gen_pcb.py
FREEROUTING_JAR=/path/to/freerouting-2.0.1.jar python3 tools/route.py
kicad-cli pcb drc --schematic-parity totoro-rev-a/totoro-rev-a.kicad_pcb
python3 tools/export_jlc.py
```

Board stack-up: 4 layers. Signals on the outer layers, inner layer 1 is a solid
GND plane and inner layer 2 a solid 3V3 plane. Power nets use 0.3 mm tracks,
signals 0.2 mm. Routed vias are 0.6 / 0.3 mm; the thermal vias inside the ESP32
and TPS63001 footprints are 0.2 mm, within JLC's standard 4-layer process.
