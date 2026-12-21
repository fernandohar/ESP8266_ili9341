# ChatGPT Code Agent Simulator Guide

This file explains how a code agent (or human) can run this project in the
simulator.

## Project location

- Simulator project root: `GameBase/`
- Simulator environment name: `esp32-wroom`
- Simulator config files:
  - `GameBase/diagram.json`
  - `GameBase/wokwi.toml`

## Prerequisites

1. PlatformIO CLI is installed (`pio` command available).
2. Wokwi is available in your environment:
   - VS Code extension flow (**Wokwi: Start Simulator**), or
   - Wokwi CLI flow.

## Build and run (simulator)

From the repository root:

```bash
cd GameBase
pio run -e esp32-wroom
```

Then start the simulator using one of these:

- VS Code command palette: **Wokwi: Start Simulator**
- Wokwi CLI (if installed for your setup)

## Important notes

- Do **not** use the default `esp32-hw` environment for simulation.
- Use `esp32-wroom` for Wokwi because it enables `WOKWI_CAP_TOUCH`.
- `wokwi.toml` points to `.pio/build/esp32-wroom/firmware.bin`, so the
  `pio run -e esp32-wroom` build step must be completed first.

## Quick troubleshooting

- `firmware.bin not found`
  - Re-run:
    ```bash
    cd GameBase
    pio run -e esp32-wroom
    ```

- Simulator starts but behavior looks wrong
  - Confirm you built `esp32-wroom`, not `esp32-hw`.
  - Confirm `diagram.json` and `wokwi.toml` are present in `GameBase/`.

- Need physical board instructions instead
  - See `GameBase/README.md` for hardware wiring and flashing details.
