# OpenBot Keypad: design files

Enclosure, keycaps and screen mockups for the keypad.

## Enclosure and keycaps

| File | What it is |
|---|---|
| `Case.v2.sc` | Current enclosure model (SolidCraft source). Edit this one |
| `Case.v2.step` | STEP export of the v2 case, for other CAD tools |
| `Case.sc` | Earlier version of the enclosure model |
| `Case.3mf` | Case body, ready to slice and print |
| `Cover.3mf` | Cover, ready to slice and print |
| `Plate.3mf` | Button plate, ready to slice and print |
| `Keycaps.3mf` | Keycaps, ready to slice and print |
| `1.00u.step` | A standard 1u keycap, used as the reference for the keycaps |
| `*.sc.bak` | Automatic SolidCraft backups. Safe to ignore |

## Screen and panel mockups

| File | What it is |
|---|---|
| `mockup.html` | HTML mockup of every keypad screen, using the hackspace colours. Open it in a browser |
| `openbot-screens.png` | All the screens from the mockup in one image |
| `openbot-open-colour-options.png` | Two colour options for the "open" screen: green or hackspace blue |
| `panel-open.png` | Front panel with the screen showing the space open |
| `panel-entry.png` | Front panel with the screen showing hours being typed in |

The screen text used by the firmware is in
[`../esphome/openbot_ui.h`](../esphome/openbot_ui.h).
