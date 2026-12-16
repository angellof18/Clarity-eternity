# Eternity

A themed clock for the Enlightenment desktop, written in C with Elementary.
Digital and analogue clocks, timezones, alarms, a countdown timer, and a world
daylight map. Each of the four themes includes its own alarm sound.

## Build and run

Requires EFL, `edje_cc`, Meson, Ninja, GNU gettext, and a C compiler.
Eternity bundles and installs `evaw`, a portable WAV player based on Vincent
Torri’s `wav_play`. On Linux, building it requires the ALSA development files.

```sh
meson setup build
meson compile -C build
ETERNITY_THEME_DIR="$PWD/build/data/themes" \
ETERNITY_ZONEINFO_DIR="$PWD/data/zoneinfo" \
PATH="$PWD/build/src/evaw:$PATH" ./build/src/bin/eternity
```

Install with `meson install -C build`. Run tests with `meson test -C build`.
Meson installs the bundled IANA timezone database under `<datadir>/eternity/zoneinfo`.
Named clocks and map coordinates use this copy. The Local clock and alarms follow
the system's local timezone. The bundled snapshot is `2026f-dirty`, as reported
by the source system's `tzdata.zi`.

Analogue is the default on first run. Use the menu to add clocks, change theme,
or switch between digital and analogue.
Keep Eternity open for alarms to ring.

## Themes

| Midnight | Atelier |
| --- | --- |
| ![Midnight theme](data/previews/elaro-midnight.png) | ![Atelier theme](data/previews/porcelain.png) |
| **Observatory** | **Crazy Lab** |
| ![Observatory theme](data/previews/undertow.png) | ![Crazy Lab theme](data/previews/voltage.png) |

See [theme details](data/themes/README.md) and [translation notes](po/README).

## Authors

- Alastair Poole — Eternity
- Vincent Torri — `wav_play`, the portable audio player bundled as `evaw`

(c) Copyright 2026. Enlightenment Development Team.
