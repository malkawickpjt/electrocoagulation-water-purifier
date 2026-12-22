# Firmware

Arduino sketches targeting an **Arduino UNO / custom `ATmega328P`** control board (5 V logic, 115200 baud Serial telemetry).

## Sketches

| Folder | Purpose | Key Libraries |
| :--- | :--- | :--- |
| [`ec_purifier_controller/`](ec_purifier_controller/ec_purifier_controller.ino) | Master **V6.2 Single-Tank SBR** state machine with decoupled filling & Faraday-law aluminum dosing, 10 s polarity reversal, 45 min settling, extraction, maintenance lockout, and overcurrent fault protection | `Wire`, `Adafruit_INA219` |
| [`commissioning_priming/`](commissioning_priming/commissioning_priming.ino) | Serial utility for safely priming pipes, checking leaks, and flushing the CTO block with EC plates locked OFF (`1`: fill, `2`: pump/flush, `0`: emergency stop) | Built-in only |
| [`hardware_diagnostics/`](hardware_diagnostics/hardware_diagnostics.ino) | Bench diagnostic loop cycling relay channels and `BTS7960` control pins while displaying live sensor readings on a `16×2` I2C LCD (`0x27`) | `Wire`, `LiquidCrystal_I2C` |

## Main Controller Pinout (`ec_purifier_controller.ino`)

| Pin | Symbol | Direction | Notes |
| :--- | :--- | :--- | :--- |
| `D2` | `FLOAT_BOTTOM` | `INPUT_PULLUP` | Storage tank empty trigger (`LOW` = empty) |
| `D3` | `FLOAT_TOP` | `INPUT_PULLUP` | Storage tank high-level failsafe (`LOW` = full, halts actuators) |
| `D4` | `XKC_TOP` | `INPUT` | Reactor upper capacitive sensor (`LOW` = water present) |
| `D5` | `R_PWM` | `OUTPUT` | `BTS7960` forward PWM (`PWM_DUTY_CYCLE = 150`) |
| `D6` | `L_PWM` | `OUTPUT` | `BTS7960` reverse PWM |
| `D7` | `R_EN` | `OUTPUT` | `BTS7960` right enable |
| `D8` | `L_EN` | `OUTPUT` | `BTS7960` left enable |
| `D9` | `IN1_SOLENOID` | `OUTPUT` | Inlet solenoid relay (active `LOW`) |
| `D10` | `IN2_PUMP` | `OUTPUT` | Extraction diaphragm pump relay (active `LOW`) |
| `D11` | `XKC_BOTTOM` | `INPUT` | Reactor lower capacitive sensor (`LOW` = water present) |
| `D12` | `BTN_ACK` | `INPUT_PULLUP` | Acknowledge maintenance / manual extraction override |
| `A4 / A5` | `SDA / SCL` | I2C | `INA219` current sensor |

> **Note:** `hardware_diagnostics.ino` uses an earlier bench-test pin mapping (including analog `pH` inputs on `A0`/`A1`) created prior to final PCB integration. Always verify wiring before flashing.

## State Machine (`ec_purifier_controller.ino`)

1. **`STATE_0_STANDBY`** — Actuators off. Starts a new batch when `FLOAT_BOTTOM` goes `LOW` (or forces extraction via `BTN_ACK`).
2. **`STATE_1_FILL_AND_DOSE`** — Runs inlet filling (`XKC_TOP`) and Faraday-law aluminum dosing (`TARGET_AL_MG = 23.0 mg` for 1.5 L ≈ 15 mg/L) independently, swapping H-bridge polarity every `10 s` and halting on `> 3.0 A`. Transitions once both filling and dosing complete.
3. **`STATE_2_SETTLING`** — Waits `45 minutes` (`2,700,000 ms`) for flocs to settle and scum to separate.
4. **`STATE_3_EXTRACTION`** — Runs the diaphragm pump until water drops below `XKC_BOTTOM`, then increments `batchCount`.
5. **`STATE_4_MAINTENANCE`** — Locks out after `MAX_BATCHES = 5` until sludge is drained via the manual ball valve and `BTN_ACK` is pressed.
6. **`STATE_FAULT`** — Halts system on overcurrent until hardware reset.

### Serial Override Commands (115200 baud)

- `STANDBY` — Force `STATE_0_STANDBY`
- `EXTRACT` — Force `STATE_3_EXTRACTION`
- `T<minutes>` — Resume `STATE_2_SETTLING` with `<minutes>` already elapsed (e.g., `T20`)

### Faraday Dosage Constant

```cpp
// Aluminum: Molar Mass = 26.98 g/mol, Valency z = 3, Faraday constant = 96485 C/mol
// Mass (mg) = [ Current (A) * dt (ms) * 26.98 ] / [ 3 * 96485 ]
const float FARADAY_CONST = 26.98 / (3.0 * 96485.0);
```

Because `1 A · 1 ms = 1 mC`, integrating `current_A * dt * FARADAY_CONST` directly yields the cumulative mass of dissolved aluminum in **mg** (neglecting parasitic side reactions).
