# W64Matrix

HUB75 LED matrix test projects for Raspberry Pi Pico / Pico W.

## Project Structure

- **`Simple_Test/`** — Minimal Arduino sketch that cycles solid colors on the matrix to verify pin connections and basic GPIO functionality.
- **`main.ino`** — Onboard LED blink sketch.
- **`flash.ps1`** — PowerShell script to compile and upload Arduino sketches via `arduino-cli`.

## Pin Mapping (V2 Layout)

| Signal | GPIO |
|--------|------|
| R1     | 6    |
| G1     | 7    |
| B1     | 8    |
| R2     | 9    |
| G2     | 10   |
| B2     | 11   |
| A      | 18   |
| B      | 19   |
| C      | 20   |
| D      | 21   |
| E      | 22   |
| LAT    | 26   |
| OE     | 27   |
| CLK    | 28   |

## Quick Start

### Prerequisites

- [arduino-cli](https://arduino.github.io/arduino-cli/)
- earlephilhower RP2040 core (`arduino-cli core install rp2040:rp2040`)

### Build & Flash

```powershell
.\flash.ps1 -SketchDir Simple_Test
```

Hold BOOTSEL on the Pico and press RESET before running the script.
