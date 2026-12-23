# GameBase (ESP32 + ILI9341)

A small handheld-style game console running on an ESP32 with a 240x320 ILI9341
TFT display and an XPT2046 resistive touch panel. A map-style **hub** menu
launches eleven mini-games plus a Settings screen with audio controls and touch calibration.

## Scenes


| Scene                      | What it is                                                                                                                                                           |
| -------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **Home (Scene_PetTotoro)** | Home screen. Our pet, will walk around in the home screen.Tap Totoro to get its attention, hold still on it to pat it, drag it to pick it up, or tap the grass to send it walking. Totoro drops a soot a minute or two after every meal, and more appears every 15-25 min (the first a few minutes after power-on); pick **Clean** in the menu and swipe the broom over it. Press "Home" to open the menu (or put the broom away)                                       |
| **Acorn Catch**            | Catch falling acorns before Chu (the rival) grabs them; dodge falling soot; acorns speed up over time and the clock extends as you collect. Reach the target to win. |
| **Tic-Tac-Toe** | Play as Cat Bus against Mei (CPU), or take turns locally on a wooden grid over the home forest. |
| **Susuwatari Hunt**        | Tap soot sprites as they appear in timed rounds across five levels.                                                                                                  |
| **Cat Bus Cross** | Guide Mei through staggered gates to the bus stop. Avoid soot sprites and Cat Buses across five roads. Three lives. Choose Easy, Hard or Expert. |
| **Slide Puzzle**           | The Totoro poster cut into a 3x4 sliding-tile board, freshly scrambled every round. Time Attack gives you 20 s; Normal is untimed but still pays the full purse for a sub-20 s solve. |
| **Four in a Row** | Drop red and yellow discs into a wooden board. Play against the CPU or a second player. When a weaker legal move exists, the CPU picks one 15% of the time on Easy and 4% on Hard. |
| **Traffic Race** | Alternate Left and Right on green and yellow. Stop on red. Win two of three heats. The race keeps its sound effects. Both the race and its preview have no background music. |
| **Cat Bus Dash** | Use Left and Right to move down and up, Home to shoot, and tap to pause. |
| **Forest Cafe** | Build burgers bottom up for 15 seconds. Left adds tomato, Home lettuce, Right patty. Buns and serving are automatic. A wrong layer freezes input for 0.5 seconds while the round clock continues. Earn 2 coins below 5 burgers or 10 at 5 plus 5 per extra burger. Tap the upper half to pause. Home or OK returns to Play after time runs out. |
| **Forest Run** | Home starts the run and jumps. Hold for higher jumps. Clear bicycles, bounce on soot and collect acorns. Tap the screen for Resume or Quit. Finish with a heart left for 5 coins plus one per acorn. |
| **Forest Descent** | Guide Mei down 15 branches on Easy or 30 on Hard to reach the flowered forest floor. |
| **Coin Reward**            | Shared payout screen. Every mini-game exits through it, banking and announcing the coins earned before returning home.                                               |
| **Settings**               | Sound and touch calibration.                                                                                                                                         |

## Screenshots

### Prototype (hardware)
![ESP32 handheld prototype wiring photo](assets/readme_prototype_photo.jpg)

### Prototype screen (real device)
![Totoro running on the real prototype display](assets/readme_prototype_screen.jpg)

### Simulator screenshot
![Totoro running in the simulator](assets/readme_simulator_screenshot.jpg)


### Game selection

In Play, use **Left** and **Right** to browse. Press **Home** or tap **Start**
to launch the selected game. Tap **Back** at the lower left to return to the
pet menu.

### Home audio

Open **Settings → Sound** (or press Right in Settings). Use **− / +** to
adjust Music and Effects independently through Off, Low, Medium and High.
Both default to High, matching the previous On setting. Each adjustment
previews the selected sound unless muted. The passive buzzer uses shorter
pulses for quieter levels, so loudness and tone quality vary by note.
Tap Pitch to switch music between Normal and High (one octave up).
The ESP32 stores these choices in the separate
`gameaudio` NVS namespace.

Home has no background music. In Play, a card held for 600 ms plays a
single short excerpt. Changing cards or backing out stops the excerpt.
Entering a game starts its theme from the beginning, including during mode
selection. The hardware mixer keeps music on beat and lowers its level
under sound effects. GPIO16 carries both voices as a single pulse stream
using I2S1 data output (32 kHz frames, 32 bits per frame, no clock pins).
The boot log reports 'Sound: two voices' or 'Sound: LEDC fallback'.
Wokwi and the fallback play one voice at a time with effects taking priority.
The short effects in src/BuzzerMix.h are pitch and duration approximations
of the supplied recordings. New cues replace equal or lower priority cues
to avoid delayed feedback. The MP3s are not stored on the ESP32.
All seven themes are single-voice note sequences stored in flash.

| Game | MIDI arrangement | Character |
|---|---|---|
| Acorn Catch | gogatu | Bouncy triplets |
| Tic-Tac-Toe | totoro3 verse | Spaced, answering phrases |
| Susuwatari Hunt | zubunu | Short, skittering runs |
| Cat Bus Crossing | totoro3 chorus | Bright, driving hook |
| Slide Puzzle | tukamo | Slow, sustained melody |
| Four in a Row | kaze | Flowing 84 BPM line |
| Forest Descent | l1002_04 (Sanpo) | March accelerated to 132 BPM |

**Forest Descent** — Pick Easy or Hard with Left/Right and Home, or tap a mode.
Hold Left/Right or touch either half of the screen to run. Walk off a branch to
drop, then steer in the air. Stay between the top bar and the bottom edge.
You have three lives and restart on your last landing. Mei starts lower on screen
so you have 3.6 seconds before reaching the top at the initial scroll speed.
On Hard, brake early on moss. At full speed, reversing takes about 0.45 seconds.
Stumps force you across the branch and back along the one below. Cracked wood
shakes after 0.6 s and breaks after 1.2 s of standing. Escape for 10 coins on Easy or 20 on Hard, plus two per acorn.
At the end of a game, the results panel shows your stats and payout. Press Home or tap OK to return to Play with the same game selected. Traffic Race shows the panel after all three heats.

**Cat Bus Cross controls** — Select with Left/Right and Home, or tap a difficulty. At READY press Home or tap to start. Press Home or tap the upper half to hop through a green arrow. Hold Left or Right, or touch the corresponding side of the lower half, to move along a road. A blocked hop costs no life.

| Mode | Buses / soot | Speed | Flood starts | Time per row | Win reward |
|---|---|---|---|---|---|
| Easy | 2 / 6 | Normal | Never | — | 1× |
| Hard | 4 / 6 | +25% | 10 s | 1 s | 2× |
| Expert | 4 / 8 | +35% | 8 s | 0.8 s | 3× |

Expert chooses one of 32 gate layouts per round. In Hard and Expert, watch for soot peeking up during the final three seconds before the start strip floods. Each lost life resets the flood clock. Acorns add two coins each on a win. A leaf protects Mei from one traffic collision, but the flood still costs a life.

> For contributors / AI agents: see `[AGENTS.md](AGENTS.md)` for the asset
> (sprite/background) generation pipeline and the rendering rules
> (`renderScene()` vs `renderFullScreen()`).

---



## Build environments

This project has two PlatformIO environments. `esp32-hw` **is the default.**


| Environment   | Target              | Touch driver             | Notes                                                     |
| ------------- | ------------------- | ------------------------ | --------------------------------------------------------- |
| `esp32-hw`    | **Physical board**  | XPT2046 (resistive, SPI) | Default. `pio run` builds this.                           |
| `esp32-wroom` | **Wokwi simulator** | FT6206 (capacitive, I2C) | Build with `-e esp32-wroom`. Calibration is compiled out. |


The two builds differ by the `-D WOKWI_CAP_TOUCH` flag (present only in
`esp32-wroom`). Never flash `esp32-wroom` to the physical board — it uses a
different touch controller and skips calibration.

---



## Flash layout for 4 MiB hardware

The `esp32-hw` environment and its derivatives use [max_app.csv](max_app.csv).
Wokwi uses the separate Arduino `min_spiffs.csv` layout with two 1,920 KiB app slots to fit the game artwork. The table below applies only to hardware.

| Partition | Start | Size | Contents |
| --- | --- | --- | --- |
| `nvs` | `0x9000` | 20 KiB | Pet save, game progress and touch calibration |
| `app0` (factory) | `0x10000` | 4,032 KiB | Game, sprites and backgrounds |

The first 64 KiB includes the bootloader, partition table, NVS and alignment
space. Use USB for updates. There is no second OTA slot, SPIFFS or flash
core dump storage. The Arduino core may log a missing core dump partition
at boot. Check for `Start up Completed` on serial to confirm startup.

A normal upload preserves NVS. Before migrating from the default 4 MiB
layout, back up NVS to a new file outside the repository. For example,
with esptool 4 on macOS, adjust the port for your board.

```bash
esptool.py --chip esp32 --port /dev/cu.usbserial-0001 read_flash 0x9000 0x5000 ~/pet-nvs-$(date +%Y%m%d-%H%M%S).bin
```

Verify the backup is 20,480 bytes. Use the normal upload below to install
both the partition table and firmware. Avoid a full erase when migrating.

## Flash to the physical board

The board enumerates as `/dev/cu.usbserial-0001` on macOS (yours may differ; run
`pio device list` to check).

```bash
# Build + upload to the ESP32 (esp32-hw is the default env)
pio run -t upload

# Open the serial monitor (115200 baud)
pio device monitor
```

If upload fails with "port is busy / Resource temporarily unavailable", a serial
monitor is still holding the port — close it first (`Ctrl-C` in the monitor, or
close the monitor terminal), then upload again.

---



## Run in the Wokwi simulator

The simulator uses `[diagram.json](diagram.json)` and `[wokwi.toml](wokwi.toml)`
(which points at the `esp32-wroom` build output).

`diagram.json` is generated by
[`tools/gen_wokwi_diagram.py`](tools/gen_wokwi_diagram.py), which also checks
every wire against the pin numbers the firmware actually uses (`TFT_*` in
`platformio.ini`, `BTN_*_PIN` in `src/Input.h`, `SPEAKER_PIN` in
`src/GameScene.h`). Run `python3 tools/gen_wokwi_diagram.py --check` after
changing a pin. If you rearrange parts in the Wokwi editor, copy the new
`top`/`left`/`rotate` back into that script's `PARTS` — rerunning it overwrites
`diagram.json`.

```bash
# 1. Build the simulator firmware (NOT the default env)
pio run -e esp32-wroom

# 2. Start the simulator (VS Code "Wokwi: Start Simulator", or the Wokwi CLI)
```

Because `wokwi.toml` references `.pio/build/esp32-wroom/firmware.bin`, you must
build `-e esp32-wroom` before starting the simulator.

---



## Wiring — Display (ILI9341 + XPT2046)

The display and the touch controller **share the SPI clock and MOSI** (`SCK` /
`MOSI`). Only the chip-select lines differ: `CS` for the display, `T_CS` for touch.

> **⚠️ Do NOT connect the LCD's** `SDO`**/**`MISO` **pin.** `GPIO19` (MISO) is used by the
> **touch controller only** (`T_DO`). Wiring the LCD `SDO` here breaks touch — see
> the [MISO note](#miso-warning) below.

Display wiring: ESP32 to ILI9341 + XPT2046

*Illustration only — the table below is the source of truth.*


| Display pin     | ESP32 GPIO         | Build flag    | Wire (in image)   |
| --------------- | ------------------ | ------------- | ----------------- |
| VCC             | 3V3                | —             | red               |
| LED (backlight) | 3V3                | —             | red               |
| GND             | GND                | —             | black             |
| SCK             | GPIO18             | `TFT_SCLK`    | yellow (shared)   |
| SDI (MOSI)      | GPIO23             | `TFT_MOSI`    | green (shared)    |
| SDO (MISO)      | **DO NOT CONNECT** | `TFT_MISO`    | — (see note)      |
| CS              | GPIO5              | `TFT_CS`      | orange            |
| DC              | GPIO2              | `TFT_DC`      | purple            |
| RESET           | GPIO4              | `TFT_RST`     | white             |
| T_CLK           | GPIO18             | (shared SCK)  | yellow (shared)   |
| T_DIN (MOSI)    | GPIO23             | (shared MOSI) | green (shared)    |
| T_DO (MISO)     | GPIO19             | `TFT_MISO`    | blue (touch only) |
| T_CS            | GPIO15             | `TOUCH_CS`    | gray              |
| T_IRQ           | *not connected*    | —             | —                 |


Notes:

- **Do NOT connect the LCD's** `SDO`**/**`MISO` **pin.** `GPIO19`
is wired to the touch controller's `T_DO` **only**. Most ILI9341 modules do not
tri-state the LCD `SDO` output when the LCD is deselected, so if the LCD `SDO` is
also wired to `GPIO19` it fights the XPT2046 on every touch read: the panel still
draws fine, but touch reads come back as garbage (low `Z`, pinned `X`/`Y`) and
touch appears completely dead. The firmware never reads pixels back from the
panel, so the LCD `MISO` line is not needed. **This is the #1 cause of "touch
stopped working" after rewiring.**
- `T_IRQ` is left unconnected. Touch is polled via TFT_eSPI `getTouch()`, so the
interrupt line is not required.
- Pin numbers live in `platformio.ini` under `[env:esp32-hw]` `build_flags`.
- If you see resets/brownouts when the backlight is on, the 3V3 rail may be
marginal over USB — power the display from a stronger 3V3 source.

---



## Wiring — Physical buttons (not required, optional)

Three momentary push buttons drive the menu (Left / Home / Right). They are
**active-LOW with the ESP32 internal pull-ups**, so each button just connects a
GPIO to GND — **no external resistors needed**.

Button wiring: 3 push buttons to ESP32


| Button | ESP32 GPIO | Firmware constant (`src/Input.h`) |
| ------ | ---------- | --------------------------------- |
| LEFT   | GPIO13     | `BTN_LEFT_PIN`                    |
| HOME   | GPIO27     | `BTN_HOME_PIN`                    |
| RIGHT  | GPIO14     | `BTN_RIGHT_PIN`                   |


Each button: one leg → the listed GPIO, the other leg → a common **GND** rail.

```
 GPIO13 ──[ LEFT  btn ]──┐
 GPIO27 ──[ HOME  btn ]──┼── GND
 GPIO14 ──[ RIGHT btn ]──┘
```

The buttons are optional for basic play (the game is touch-driven), but **Left +
Right double as a touch-calibration escape hatch** (see below), so wiring them is
recommended.

---



## Touch calibration

Calibration data (`calData[5]`) is stored in ESP32 **NVS** and survives reboots.
On the very first boot after a flash-erase (empty NVS), the firmware
automatically launches calibration. Follow the on-screen prompt and **tap each
corner arrow** as it appears.

### How to (re)enter calibration

There are four ways — you can never get locked out:

1. **Serial command (most reliable — needs neither touch nor buttons).**
  Open the serial monitor at 115200 and send `c` (or `C`). The device
   calibrates, saves, and reboots.
2. **Boot combo (hardware escape hatch).** Hold **LEFT + RIGHT** while pressing
  the board's reset/EN button. Works even when the stored calibration is
   completely wrong (calibration reads raw ADC values, not the stored mapping).
3. **Settings screen.** From the hub, open **Settings**, then tap the
  **"Calibrate Touch"** button — or press the **LEFT** button while in Settings.
4. **Empty NVS.** After `pio run -t erase`, the next boot auto-calibrates.



### Factory-reset the board

**This also deletes the pet save and game progress.** Use the recalibration
procedure above to reset touch calibration alone.

```bash
pio run -t erase     # wipes flash + NVS (clears saved calibration)
pio run -t upload    # reflash; next boot auto-calibrates
```

> Only the `esp32-hw` build has calibration. In `esp32-wroom` (Wokwi) the touch
> is capacitive and needs no calibration, so all the above is compiled out.

