# Home dashboard

My reTerminal E1003 screen, based on [vcanuel/reterminal-e1003-ha](https://github.com/vcanuel/reterminal-e1003-ha) (MIT).

- `home/`: my screen: `home.yaml` (layout), Energy, Transit, Alarm, thermostat and temperature history pages, the date and time tile, and the sports box (Knicks, Giants, next F1 session).
- `home/ha-package.example.yaml`: the Home Assistant package that makes the transit and sports sensors. Sports needs [TeamTracker](https://github.com/vasqued2/ha-teamtracker) (HACS). Put in your stops and TeamTracker sensors, then copy to `/config/packages/`.
- `home/local.yaml` (not committed): stop names, entity ids and inverter serials. Start from `home/local.example.yaml`.
- Local changes to the upstream widgets: `widgets/lights.h`, `widgets/weather.h`, `widgets/weather.yaml`.

Flash: copy `secrets.example.yaml` to `secrets.yaml` and `home/local.example.yaml` to `home/local.yaml`, fill them in, then `esphome run home/home.yaml --device <ip>`.

The upstream README follows.

---

# reterminal-e1003-ha

[![Build](https://github.com/vcanuel/reterminal-e1003-ha/actions/workflows/build.yml/badge.svg)](https://github.com/vcanuel/reterminal-e1003-ha/actions/workflows/build.yml)

Home Assistant dashboard for the **Seeed reTerminal E1003** (10.3" ePaper, 1872×1404, 16 gray levels, GT911 touch),
in **plain ESPHome**: nothing to set up in Home Assistant besides allowing actions.

![Dashboard (example.yaml, rendered by the simulator)](docs/example.png)

## Features

- Weather (current + 5 days) and calendar fetched with the HA actions `weather.get_forecasts` /
  `calendar.get_events` and `response_template`: no template sensor to create in HA.
- Rooms (climate.*), power, lock, electric car, lights, presence through `homeassistant` sensors.
- Touch: month calendar (header date or calendar widget; previous / next month), weather sub-page (details, next 12 hours, next 7 days), room sub-page (target −/+, hvac mode), electricity sub-page (HomeWizard P1: rate,
  capacity tariff, last 24 h / 14 days), Tesla sub-page
  (TeslaMate: charge, vehicle, climate, tyres, software), lock sub-page (lock / unlock / open, with
  confirmation; doorbell next to it: Ring to Open, buzz, last ring; shown by itself when someone rings, on mains;
  bell on the front door tile while Ring to Open is on), feedback beep, back to the dashboard after 2 min.
  Touching anywhere else refreshes the screen.
- Power: mains/battery detection through the **SY6974B** charger (I2C 0x6B, REG08 bit 2), with a voltage-jump
  fallback. On mains: refresh every 5 min + touch. On battery: one refresh, then 30 min deep sleep
  (wake-up with the green button).
- Entities in HA: temperature / humidity (on-board **SHT4x**, I2C 0x44), battery, mains, charge status and
  charger faults (SY6974B REG08 / REG09), last refresh, current page, wake-up and reset reasons, CPU temperature,
  free heap / PSRAM, uptime; buttons Refresh / Beep / Restart; switch "Prevent sleep" (stays awake on battery).
- On-screen texts in English or French (`language` substitution; see `ui_strings.h` to add a language).

## Layout of the repo

```
hardware.yaml        hardware package (display, touch, buzzer, LED, battery, charger, sleep, Wi-Fi/API/OTA)
fonts.yaml           shared fonts (Inter + Material Design Icons, downloaded at build time)
ui.h, ui_strings.h   drawing helpers, touch zones, sub-pages; on-screen texts per language
widgets/<name>.yaml  the widget's HA sensors, entities passed as vars
widgets/<name>.h     draws the widget inside a rectangle (+ touch zones / sub-page)
example.yaml         example screen, to copy into private/ (ignored by git) for your own screen
simulator.yaml       replaces hardware.yaml on a computer to render the screenshots (docs/)
```

| Widget | Package (vars) | Drawing |
|---|---|---|
| Header (date, last update, power) | `widgets/header.yaml` | `ui::header(it, {x, y, w, h}, "agenda")` (date opens the month view) |
| Weather, current + 5 days + sub-page | `widgets/weather.yaml` (`id`, `entity`) | `id(weather)(it, {x, y, 980, 620})` |
| Calendar + month view | `widgets/agenda.yaml` (`id`, `calendars`, `title`, `duration`, `max_events`, `max_chars`) | `id(agenda)(it, {x, y, w, h})` |
| Room (climate.*) + sub-page | `widgets/room.yaml` (`id`, `entity`, `name`, `modes`, `step`), one per room | `ui::rooms(it, r, "Rooms", {id(living_room), ...})`, or a tile for one room with target -/+ whose title opens every room: `ui::heating(it, {x, y, 370, 220}, "Heating", id(living_room_tile), {id(living_room), ...})` |
| Power | `widgets/power.yaml` (`id`, `entity`, `title`, `subtitle`) | `id(power_meter)(it, {x, y, 370, 220})` |
| Electricity (HomeWizard P1) + sub-page | `widgets/p1meter.yaml` (`id`, `meter`: entity prefix, `title`, `subtitle`) | `id(power_meter)(it, {x, y, 370, 220})` |
| Lock + sub-page | `widgets/lock.yaml` (`id`, `entity`, `name`, `subtitle`) | `id(front_door)(it, {x, y, 370, 220})` |
| Doorbell (Nuki Opener): panel on the lock sub-page (`page`) or own tile | `widgets/opener.yaml` (`id`, `entity`, `ring`, `name`, `page`) | `id(doorbell)(it, {x, y, 370, 220})` (optional) |
| Electric car | `widgets/car.yaml` (`id`, `name`, `battery`, `range`, `charger_power`, `plugged`) | `id(car)(it, {x, y, 370, 220})` |
| Tesla (TeslaMate) + sub-page | `widgets/tesla.yaml` (`id`, `car`: entity prefix, `name`) | `id(car)(it, {x, y, 370, 220})` |
| Lights: light timer (HA script), sub-page with All on / All off and one toggle per light | `widgets/lights.yaml` (`id`, `timer`: script.*, `timer_label`, `title`, `minutes`) + `widgets/light.yaml` (`id`, `entity`, `name`, `panel`), one per light | `id(lights)(it, {x, y, 370, 220})` (tile) or `id(lights)(it, {x, y, 764, 600})` (panel with every light) |
| Presence (person.*) | `widgets/person.yaml` (`id`, `entity`, `name`), one per person | `ui::presence(it, r, "Presence", {id(alice), ...})` |

Each package exposes a global `id(<id>)` that draws the widget inside the given rectangle; the screen file lists
its packages and places the widgets in a short lambda (see `example.yaml`):

```yaml
packages:
  hardware: !include hardware.yaml
  weather: !include { file: widgets/weather.yaml, vars: { id: weather, entity: weather.home } }
display:
  - id: !extend epaper_display
    lambda: |-
      if (ui::begin(it)) return;   // Wi-Fi setup screen or sub-page
      id(weather)(it, {40, 160, 978, 620});
```

Writing a widget: a `widgets/<name>.h` with a function `ui::<name>(Display &it, Rect r, ...)` (helpers `ui::txt`,
`ui::tile`, `ui::title`, `ui::zone` for a touch zone, `ui::open` for a sub-page, `ui::tr()` for translated texts),
and a `widgets/<name>.yaml` declaring its sensors and, if it calls an HA action on each refresh, adding it to the
shared script: `script: [{ id: !extend fetch_data, then: [...] }]`. Material Design icons: the `i_s` font of
`fonts.yaml`, to extend with `font: [{ id: !extend i_s, glyphs: [...] }]`. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Usage

```bash
uv venv .venv && uv pip install --python .venv esphome      # ESPHome >= 2026.7 (it8951 driver)
cp secrets.example.yaml secrets.yaml                          # api_key, ota_password, ap_password
mkdir -p private && cp example.yaml private/my-screen.yaml    # private/ is ignored by git
# in private/my-screen.yaml: prefix the paths with ../ (hardware.yaml, widgets/...) and set your HA entities
.venv/bin/esphome run private/my-screen.yaml --device /dev/cu.wchusbserial*   # first flash over USB (CH340)
.venv/bin/esphome run private/my-screen.yaml --device <ip>                    # then over the air
```

1. On first boot the screen opens the `reTerminal-E1003` access point: pick your home Wi-Fi there.
2. HA discovers the device (ESPHome integration).
3. **ESPHome device options > "Allow the device to perform Home Assistant actions"** (otherwise weather and calendar
   stay empty, and the lock does not respond).

## Screenshots (simulator)

`simulator.yaml` replaces `hardware.yaml` with ESPHome's `host` platform and an in-memory display: it draws
`example.yaml` with demo data, saves the dashboard and the weather, month, room, electricity, car, lock, heating and lights sub-pages, then exits. No screen or Home Assistant
needed.

```bash
ESPHOME_SNAPSHOT_DIR=$PWD/docs .venv/bin/esphome -s name reterminal-sim -s hardware simulator.yaml run example.yaml --no-logs
for f in example example-weather example-month example-room example-power example-car example-lock example-heating example-lights; do sips -s format png docs/$f.bmp --out docs/$f.png && rm docs/$f.bmp; done   # macOS
```

<img src="docs/example-weather.png" width="400" alt="Weather sub-page"> <img src="docs/example-month.png" width="400" alt="Month view"> <img src="docs/example-room.png" width="400" alt="Room sub-page">
<img src="docs/example-power.png" width="400" alt="Electricity sub-page"> <img src="docs/example-car.png" width="400" alt="Tesla sub-page">
<img src="docs/example-lock.png" width="400" alt="Lock sub-page"> <img src="docs/example-lights.png" width="400" alt="Lights sub-page">
<img src="docs/example-heating.png" width="400" alt="Heating page">

## Known limitations

- Plugging in USB does not wake the screen (the charger interrupt reaches no GPIO): green button or next wake-up
  (≤ 30 min). For an OTA update on battery: plug in USB, then press the green button.
- Touch only works while awake, so in practice on mains.

## License and credits

Code under the [MIT](LICENSE) license. Contributions: see [CONTRIBUTING.md](CONTRIBUTING.md).

Fonts downloaded at build time, not included in the repo:
[Inter](https://rsms.me/inter/) (SIL Open Font License 1.1, via Google Fonts) and
[Material Design Icons](https://pictogrammers.com/library/mdi/) v7.4.47 (Apache 2.0, Pictogrammers).
Independent project, not affiliated with Seeed Studio, ESPHome or Home Assistant.
