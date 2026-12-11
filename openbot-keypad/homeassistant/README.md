# OpenBot Keypad: Home Assistant test bench

Lets a home Home Assistant play the hackspace side of OpenBot, so the keypad can be built
and every interaction tested away from the space. Nothing here touches the hackspace's
broker or Slack.

```
keypad (CYD) ──MQTT──▶ Mosquitto add-on (home HA)
                         ├─ openbot_test.yaml: stand-in hardware2mqtt + simulated knob
                         ├─ fake Slack (logbook)
                         └─ (optional) the real hardware2mqtt script on a PC
```

## Files

| File | Purpose |
|---|---|
| `openbot_test.yaml` | HA package: a stand-in for hardware2mqtt, a simulated knob, a fake Slack that writes to the logbook, and test controls (service on/off, slow reply, "expire in N minutes", clear retained status) |
| `openbot_test_dashboard.yaml` | One dashboard view showing the status and the test controls |

The stand-in publishes the same topics as the patched hardware2mqtt: plain `openbot/open`,
`hours` and `closing`, the retained `openbot/state` JSON, and `openbot/message` last.
Messages are prefixed `[TEST]`.

## Setup

1. **MQTT broker.** Install and start the **Mosquitto broker** add-on, then configure
   the **MQTT** integration that Home Assistant offers.
2. **A login for the keypad.** Add an HA user called `openbot` (Settings → People → Users;
   needs Advanced mode). Turn on "Can only log in from the local network".
3. **Install the package.** Copy `openbot_test.yaml` to `/config/packages/` and make sure
   `configuration.yaml` has:
   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```
   Check the configuration, then restart.
4. **Dashboard.** Create a dashboard, open the raw configuration editor and add the contents
   of `openbot_test_dashboard.yaml` as an item under `views:`.
5. **Flash the keypad** (see [`../esphome`](../esphome/)) with `mqtt_server` set to HA's IP
   address and the `openbot` login in `secrets.yaml`.

The dashboard should then show **OpenBot keypad online = Connected**.

## Testing the real hardware2mqtt

To run the real script from [`../../openbot/hardware2mqtt`](../../openbot/hardware2mqtt)
instead of the stand-in:

1. Turn **off** "OpenBot test: built-in service", otherwise both will answer.
2. `pip install "paho-mqtt<2"` (the script uses the 1.x API).
3. Copy `example.config.ini` to `config.ini` and set `server` to HA's IP address.
4. Mosquitto needs a login and the script has no setting for one. For this test only, add
   `client.username_pw_set("openbot", "<password>")` after `client = mqtt.Client()`.
   Don't commit it.
5. Run `python script.py`.

## What to test

- Open (WAKE, `3`, OPEN), extend, and close (WAKE, CLOSE, CLOSE): one fake Slack post each,
  with the right tune.
- A single CLOSE that times out or is cancelled with RESET posts nothing.
- A button pressed while the screen is asleep only wakes it.
- OPEN with no hours, `0`, or more than 12 shows "Not sent" with the reason.
- Pressing the simulated knob wakes the keypad and shows "Set via knob".
- Slow reply, service off and broker stopped each show the right message.
- "Expire in 1 minute": the reminder chime plays every 3 minutes for 15 minutes, and stops
  if the space is extended or closed.
- Rebooting the keypad shows the status straight away, with no chime.

## Moving to the hackspace

Put the hackspace values back in the keypad's `secrets.yaml` and reflash. The package can
stay in your home HA (it only uses your home broker), or you can delete it and restart.
