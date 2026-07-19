# W64Matrix

HUB75 LED matrix driver for Raspberry Pi Pico W with Waveshare RGB-Matrix-P-64x64 (64×64 LED matrix).

Includes WiFi clock synchronization, NTP time sync, and responsive display rendering with proper power sequencing handling.

## Project Structure

- **`src/`** — Main application code
  - `main.ino` — Main application with WiFi/NTP sync and deferred display rendering
  - `matrix_display.cpp/h` — HUB75 matrix driver and graphics library
  - `clock_sync.cpp/h` — WiFi and NTP time synchronization
  - `hub75_pins.h` — Pin configuration (critical: must match Waveshare wiring)
  - `secrets.h` — WiFi credentials (auto-generated, Git-ignored)
  - `secrets_example.h` — Template for creating secrets.h
- **`flash.ps1`** — PowerShell script to compile and upload sketches via `arduino-cli`

## Pin Mapping (Waveshare RGB-Matrix-P-64x64)

**CRITICAL**: These pins must match the Waveshare manufacturer's documentation. Incorrect pinout is the most common cause of matrix display failures.

| Signal | GPIO | Purpose |
|--------|------|---------|
| R1     | 0    | Red channel, top half of matrix |
| G1     | 1    | Green channel, top half |
| B1     | 2    | Blue channel, top half |
| R2     | 3    | Red channel, bottom half |
| G2     | 4    | Green channel, bottom half |
| B2     | 5    | Blue channel, bottom half |
| A      | 6    | Row address bit 0 |
| B      | 7    | Row address bit 1 |
| C      | 8    | Row address bit 2 |
| D      | 9    | Row address bit 3 |
| E      | 10   | Row address bit 4 |
| CLK    | 11   | Shift register clock |
| LAT    | 12   | Latch signal |
| OE     | 13   | Output enable |

**Source**: [Waveshare RGB-Matrix-P-64x64 Wiki](https://www.waveshare.com/wiki/RGB-Matrix-P-64x64)

### Pin Configuration Issues & Solutions

#### Problem: Matrix doesn't display or shows garbage data

**Root Cause**: Incorrect GPIO pin assignments. The most common issue is using outdated or generic HUB75 pinouts that don't match the Waveshare configuration.

**Solution**: 
1. Verify your wiring against the official Waveshare documentation (link above)
2. Update `src/hub75_pins.h` with the correct pin assignments
3. Ensure all pins are properly connected to the HUB75 connector
4. Check that pin assignments don't conflict with:
   - USB power pins
   - Pico W WiFi/BLE components (typically use different GPIO ranges)
   - Other connected peripherals

**Example**: The original code used pins 6-28 which didn't match Waveshare's recommended layout. The fix involved:
- Moving RGB data pins from GPIO 6-11 to GPIO 0-5 (more efficient, fewer conflicts)
- Shifting address pins to GPIO 6-10
- Adjusting control pins to GPIO 11-13

After correcting the pinout according to Waveshare docs, the matrix displayed correctly.

## Power & Electrical Issues

### Problem: System freezes or produces no output when Pico W and matrix are powered simultaneously

**Root Causes**:
1. **Power transients** — Matrix power surges cause noise on Pico W's 3.3V rail
2. **GPIO initialization race condition** — GPIO hardware not stable during simultaneous startup
3. **Display refresh interference** — Matrix refresh cycles competing with Pico W initialization

**Solutions Implemented**:

#### 1. Power Sequencing Delay (1000ms)
```cpp
// main.ino - setup()
Serial.println("[setup] Waiting for matrix power to stabilize...");
delay(1000);  // Allow matrix power supply to stabilize
Serial.println("[setup] Power stabilization complete, initializing GPIO...");
initPanel();
```
- Adds 1-second delay after serial init but before GPIO operations
- Allows power supply transients to settle
- Critical for simultaneous power-up scenarios

#### 2. GPIO Initialization Hardening (100µs settling delays)
```cpp
// matrix_display.cpp - initOutputPin()
static void initOutputPin(uint pin) {
  gpio_init(pin);
  delayMicroseconds(100);      // Hardware settle time
  gpio_set_dir(pin, GPIO_OUT);
  delayMicroseconds(100);      // Direction change settle time
  gpio_put(pin, 0);
}
```
- Adds 100µs delays between GPIO operations
- Prevents race conditions during initialization
- Ensures GPIO hardware is fully ready before use

#### 3. Deferred Display Rendering (15-second sync timeout)
```cpp
// main.ino - loop()
if (!displayReady) {
  // Don't refresh matrix until WiFi/NTP sync complete OR 15s timeout
  if (wifiConnected && timeSynced) {
    displayReady = true;
  } else if (elapsedMs >= 15000) {
    displayReady = true;  // Force display after 15 seconds anyway
  }
}

if (displayReady) {
  // Only now refresh the matrix
  refreshPanel();
}
```
- Matrix hardware initialized but NOT refreshed during critical startup period
- Prevents display refresh from interfering with initialization
- Sync monitor shows progress: "Waiting for sync... (3s) WiFi=no Time=no"
- Graceful fallback: Dashboard appears after 15s even if no WiFi/time sync

**Benefits**:
- ✅ No more system freezes with simultaneous power-up
- ✅ Clear serial debug output showing boot progress
- ✅ Robust fallback for offline scenarios
- ✅ Display stays responsive (250ms update rate)

### Hardware Recommendations

- **Power Supply**: Use separate 5V power for matrix, not USB power
  - Matrix draws significant current (500mA+ depending on brightness)
  - USB power is limited and can't supply both Pico W + matrix reliably

- **Decoupling Capacitors**: Add 100-220µF capacitor across matrix 5V power near connector
  - Buffers transients and voltage ripple
  - Standard practice for HUB75 matrices

- **Ground**: Ensure solid GND connection between Pico W and matrix
  - Use thick wire (16-18 AWG) for power/ground
  - Multiple GND connections if possible

## WiFi & Time Synchronization

### Setup

1. Create `src/secrets.h` from the template:
   ```bash
   cp src/secrets_example.h src/secrets.h
   ```

2. Edit `src/secrets.h` with your WiFi credentials:
   ```cpp
   #define WIFI_SSID "YourNetworkName"
   #define WIFI_PASSWORD "YourPassword"
   ```

3. **Important**: `secrets.h` is Git-ignored and won't be committed to version control

### Behavior

The system attempts to:
1. Connect to WiFi (timeout: 15 seconds)
2. Sync time via NTP from `pool.ntp.org` (timeout: 15 seconds)
3. Display dashboard with live time once synced

**Offline Fallback**: If WiFi isn't available or NTP sync fails, the dashboard displays anyway after 15 seconds with "--:--" for the time display.

### Serial Debug Output Example

**Success (WiFi + NTP sync)**:
```
=== W64Matrix dashboard demo ===
[setup] Waiting for matrix power to stabilize...
[setup] Power stabilization complete, initializing GPIO...
[setup] Waiting for WiFi and NTP sync... (max 15 seconds)
[clock] WiFi connect attempt to SSID: MyNetwork
[clock] WiFi connected, IP=192.168.1.100
[clock] Starting NTP sync with pool.ntp.org
[clock] Clock synced to 2026-06-07 14:30:45
[sync] WiFi + NTP sync successful! Starting display refresh...
```

**Timeout Fallback**:
```
=== W64Matrix dashboard demo ===
[setup] Waiting for matrix power to stabilize...
[setup] Power stabilization complete, initializing GPIO...
[setup] Waiting for WiFi and NTP sync... (max 15 seconds)
[sync] Waiting for sync... (5s) WiFi=no Time=no
[sync] Waiting for sync... (10s) WiFi=no Time=no
[sync] 15 second timeout reached - displaying dashboard anyway
```

## Quick Start

### Prerequisites

- [arduino-cli](https://arduino.github.io/arduino-cli/)
- RP2040 core: `arduino-cli core install rp2040:rp2040`
- Waveshare RGB-Matrix-P-64x64 (64×64 HUB75 matrix)
- Raspberry Pi Pico W

### Build & Flash

1. Prepare Pico W for upload:
   - Hold BOOTSEL button
   - Press RESET button
   - Release BOOTSEL (Pico should appear as a USB drive)

2. Flash the code:
   ```powershell
   .\flash.ps1 -SketchDir .\src\
   ```

3. Monitor serial output:
   - Connect to serial port at 115200 baud
   - Watch sync progress and debug messages

## Troubleshooting

### Matrix doesn't display or shows random pixels
- Check pin assignments in `src/hub75_pins.h` against Waveshare docs
- Verify physical wiring to HUB75 connector
- Test with a different power supply

### System freezes when powering on
- Ensure 1000ms power sequencing delay is in place (main.ino setup)
- Add decoupling capacitor (100-220µF) across matrix power
- Use separate power supply for matrix, not USB

### No serial output but matrix displays
- Add 500ms delay before Serial.begin()
- Matrix power transients may interfere with UART initialization
- Check USB cable quality and connection

### WiFi/time not syncing
- Verify `src/secrets.h` has correct SSID/password
- Check WiFi signal strength at Pico W location
- Ensure NTP servers are reachable (pool.ntp.org, time.nist.gov)
- System will display anyway after 15 seconds

## Technical Notes

### HUB75 Protocol

The HUB75 protocol uses:
- **6-bit color** (2 bits per channel: R, G, B)
- **16 output rows** (5 address lines: A-E select row pair)
- **64 columns** (CLK pulses shift data into shift registers)
- **Dual-port design**: Top and bottom halves driven simultaneously (32 rows each)

### Display Refresh Rate

- 250ms update interval (main loop)
- 4 FPS effective refresh rate (sufficient for clock display)
- ~3.75 kHz pixel clock (64 columns × 16 rows × ~3.8 kHz)

### Memory Usage

- Program: 371 KB / 2 MB (17%)
- RAM: 76 KB / 262 KB (29%)
- Single 64×64 framebuffer: 4 KB (8-bit color per pixel)
