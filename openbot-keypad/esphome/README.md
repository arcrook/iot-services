# OpenBot Keypad: ESPHome firmware

Firmware for the CYD keypad. Built with ESPHome, the same tooling as the knob box in
[`../../openbot/esphome`](../../openbot/esphome).

## Files

| File | Purpose |
|---|---|
| `openbot-cyd.yaml` | Main ESPHome config: display, LVGL screens, MQTT, timers, speaker |
| `openbot_ui.h` | Button logic (`ob::handle_key()`), screen text and the RTTTL tunes |
| `input-pcf8574-matrix.yaml` | Buttons, option A: PCF8574, 4×4 matrix (default) |
| `input-mcp23017.yaml` | Buttons, option B: MCP23017, one pin per button |
| `secrets.example.yaml` | Template for `secrets.yaml` |

Pick the wiring option under `packages:` in `openbot-cyd.yaml`. Nothing else changes.

## Build and flash

1. Copy `secrets.example.yaml` to `secrets.yaml` and fill it in. Never commit `secrets.yaml`.
2. Flash over USB the first time:
   ```
   esphome run openbot-cyd.yaml
   ```
   After that, updates can go over the air.
3. If the colours are wrong, flip `color_order` (BGR ↔ RGB), then try `invert_colors`.
4. With the expander connected, the boot log (`scan: true`) should list `0x20`. A PCF8574A
   shows up at `0x38`; change `address` to match.

You can also build from the ESPHome Device Builder add-on in Home Assistant: copy
`openbot-cyd.yaml`, `openbot_ui.h` and both `input-*.yaml` files into `/config/esphome/`.

## Settings

These are under `substitutions:` at the top of `openbot-cyd.yaml`:

| Setting | Default | Meaning |
|---|---|---|
| `mqtt_root` | `openbot` | Topic root. Must match mqtt2slack's `[openbot] endpoint` |
| `max_hours` | `12` | Highest number of hours allowed. Keep in step with hardware2mqtt's `max_request_hours` |
| `screen_timeout` | `90s` | Backlight turns off after this long with no key press |
| `ack_timeout` | `10s` | How long to wait for hardware2mqtt to reply |
| `result_display` | `10s` | How long "Posted!" or "Not sent" stays on screen |
| `entry_timeout` | `30s` | Half-typed hours are cleared after this |
| `confirm_timeout` | `5s` | How long "Close?" waits for the second CLOSE |
| `reminder_every` | `180` | Seconds between "time's up" chimes once the stated time has passed |
| `reminder_window` | `900` | Seconds after the stated time to keep reminding |
| `speaker_volume` | `60%` | Tune volume |

## Wiring

### CYD I2C header to the expander

| CYD I2C header | Expander |
|---|---|
| 3.3V | VCC (MCP23017: also RESET) |
| GND | GND (MCP23017: also A0, A1, A2, giving address 0x20) |
| IO32 (SDA) | SDA |
| IO25 (SCL) | SCL |

Power the expander from **3.3 V**, not 5 V: the ESP32 pins are not 5 V tolerant. Pin order
on the CYD header varies between batches, so check the silkscreen.

### Option A: PCF8574, 4×4 matrix (default)

P0–P3 are the column wires and P7–P4 the row wires (P7 is row 1). Each button sits between
one row wire and one column wire. No diodes or resistors are needed.

|  | col 1 (P0) | col 2 (P1) | col 3 (P2) | col 4 (P3) |
|---|---|---|---|---|
| **row 1 (P7)** | 1 | 2 | 3 | WAKE |
| **row 2 (P6)** | 4 | 5 | 6 | OPEN |
| **row 3 (P5)** | 7 | 8 | 9 | CLOSE |
| **row 4 (P4)** | RESET | 0 | – | – |

### Option B: MCP23017, one pin per button

Each button goes between its pin and a shared GND wire. Internal pull-ups are used.

| MCP23017 | Button |
|---|---|
| GPA0–GPA7 | 0–7 |
| GPB0, GPB1 | 8, 9 |
| GPB2 | OPEN |
| GPB3 | CLOSE |
| GPB4 | RESET |
| GPB5 | WAKE |
| GPB6, GPB7 | spare |

### Speaker

An 8 Ω, 1–2 W speaker plugs into the CYD's 2-pin SPEAK connector (onboard amplifier on
IO26, enabled by IO4). No extra wiring.

## Notes

- The screen uses LVGL with a 25 % partial buffer. There is no PSRAM, so a full frame
  buffer will not fit and `lambda:` drawing is not used.
- `openbot/closing` is parsed as a double. A 32-bit float is off by up to about 2 minutes
  at current epoch values.
- The "until ~HH:MM" preview rounds up to 15 minutes, the same as hardware2mqtt.
