# OpenBot Keypad

A second way to tell OpenBot the space is open. It is a 3.5" ESP32 "Cheap Yellow
Display" (CYD) with 14 buttons, mounted next to the original knob box.

Members press **WAKE**, type how many hours they will be in, and press **OPEN**. The
screen confirms what was posted to Slack. At any other time it shows whether the
space is open and until when. To close the space, press **WAKE**, then **CLOSE** twice.

The original knob OpenBot is unchanged. Both interfaces work at the same time.

![Front panel mockup](design/panel-open.png)

## How it fits in

The keypad never writes Slack messages itself. It asks `hardware2mqtt` for N hours,
so the message wording, the 15-minute rounding and the Slack post stay in one place.
The knob and the keypad always agree.

```
knob box ──────────────┐
                       ▼
keypad ── openbot/request/hours ──▶ hardware2mqtt ──▶ openbot/* ──▶ mqtt2slack ──▶ Slack
   ▲                                                    │
   └──────────── subscribes to status topics ───────────┘
```

This needs the `hardware2mqtt` change in [`../openbot/hardware2mqtt`](../openbot/hardware2mqtt):
it accepts `openbot/request/hours` and publishes a retained `openbot/state`.

### MQTT topics

| Topic | Direction | Retained | Payload |
|---|---|---|---|
| `openbot/request/hours` | keypad → hardware2mqtt | no | `1`–`12` from OPEN, `0` from CLOSE |
| `openbot/state` | hardware2mqtt → displays | **yes** | JSON: `open`, `hours`, `closing`, `source`, `message` |
| `openbot/message` | hardware2mqtt → mqtt2slack | no | Slack text. Published last; the keypad treats it as "done" |
| `openbot/open`, `openbot/hours`, `openbot/closing` | hardware2mqtt → all | no | Unchanged from before |
| `esphome/openbot/keypad/...` | keypad | — | The device's own ESPHome status and logs |

## Folders

| Folder | What is in it |
|---|---|
| [`esphome/`](esphome/) | Keypad firmware (ESPHome + LVGL) and the two button-wiring options |
| [`homeassistant/`](homeassistant/) | A home test bench: a Home Assistant package that stands in for the hackspace side, so the keypad can be tested without touching the real broker or Slack |
| [`design/`](design/) | Enclosure CAD and print files, keycaps, and screen/panel mockups |

## Hardware

- 3.5" ESP32-32E CYD (ST7796, 320×480, no PSRAM)
- 14 momentary buttons: 0–9, OPEN, CLOSE, RESET, WAKE
- PCF8574 I2C expander, buttons wired as a 4×4 matrix (an MCP23017 with one pin per button also works)
- Small 8 Ω speaker on the CYD's SPEAK connector, for the open/close/reminder tunes
- 5 V USB supply

Wiring details are in [`esphome/README.md`](esphome/README.md).

## Status

- The firmware has been checked against the ESPHome source but has not yet been
  compiled and run on the hardware.
- The `hardware2mqtt` change must be agreed with whoever maintains iot-services before
  it is deployed, because it is a shared service.
