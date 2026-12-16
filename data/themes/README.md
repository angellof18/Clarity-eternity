# Theme contract

Each theme owns a source folder and a matching build/install folder. For example:

```text
data/themes/midnight/          # EDC, palette, dial, map, surfaces, chime
build/data/themes/midnight/
  midnight.edj
  midnight.wav
```

Every theme follows this layout in its own folder. Installed bundles live in
`<datadir>/eternity/themes/<name>/`. The loader resolves `<name>/<name>.edj`;
alarm playback resolves the matching WAV beside that EDJ. `ETERNITY_THEME_DIR`
selects the parent directory containing the theme folders.

The bundled skins are:

| Theme | Visual language |
| --- | --- |
| Celestial | Celestial navy, teal, brass |
| Midnight | Elaro’s navy surfaces, pale text, and blue accents |
| Porcelain | Ivory enamel, green, curved engraving |
| Undertow | Nautical instrument case, side graduations, sea glass |
| Frequency | Vintage radio case, machined edges, amber display |
| Gant | Industrial blue, square metal panels, pale blue display |
| Folio | Ruled paper, margin lines, sepia ink, Roman dial marks |
| Nocturne | Violet deck, lunar engraving, lavender light |
| Voltage | Chamfered case, neon circuit traces, cyan and pink |

Undertow, Frequency, Gant, Folio, Nocturne, and Voltage are inspired by the themes
in the neighboring Eclair project (`eclair/data/themes/`). Their Eternity artwork
was drawn for the clock UI, using those visual languages and palettes. They are
not copies of Eclair's player layout. Every theme supplies its own case, panel,
recessed display, dial, map, and original synthesized chime.

`shared/` holds reusable EDC groups, clock hands, and line icons. Each theme includes
`../shared/eternity_common.edc` after defining its palette and images. Meson invokes
`edje_cc` with both asset directories. UI surfaces and icons are SVG sources
embedded as Edje images; animated dials and hands remain private vector scenes.
Use flat fills in dial vectors: Evas's SVG-tree duplication does not reliably
preserve gradient fills in this rendering path.

Every window case has square outer corners, irrespective of its inner panel shape.
The window has no boxed title strip. Its layered case art supplies the frame. Window
controls, tabs, and icon actions stay transparent in normal, hover, pressed,
disabled, and focus states; icon tint and underlines provide feedback. Spinner
arrows share one recessed field rather than drawing individual button boxes.

Register additional names and labels in the theme catalog in `eternity_theme.c`,
and add a Meson subdirectory in `data/themes/meson.build`. The menu reads the catalog.

| Group | Parts | Emitted signals |
| --- | --- | --- |
| `eternity/window` | `eternity.content` (swallow) | `eternity,menu`, `eternity,close`, `eternity,minimize`, `eternity,maximize`, `eternity,move`, `eternity,resize` |
| `eternity/clock` | `eternity.label`, `eternity.zone`, `eternity.time`, `eternity.date` (TEXT) | `eternity,remove` |
| `eternity/clock/analogue` | Same text parts, plus `eternity.face` (swallow) | `eternity,remove` |
| `eternity/popup`, `eternity/menu` | `eternity.title` (TEXT), `eternity.content` (swallow) | none |
| `eternity/about` | `eternity.version` (TEXT), plus artwork and descriptive text | none |

Signals use source `eternity`. The application accepts any source so theme authors
can add alternative controls. Digital and analogue clocks update once per second.
The theme controls presentation; C controls time and storage.
TEXT parts receive plain UTF-8, including user-entered names.

Analogue cards swallow a face in `eternity.face`. `eternity/analogue/artwork`
provides five SVG vector layers named `dial`, `hour`, `minute`, `second`, and `pin`,
all using a common 200 x 200 viewBox with the axle at (100, 100). Its `ink` and
`accent` group data supply hand colors. The application clones the SVG trees into
an independently owned vector scene for each face. It scales that scene on resize
and rotates hand nodes on each display frame, avoiding mapped canvas surfaces
and shared mutable SVG cache roots when scrolling or hiding a clock.

The World Clock tab contains a single shared `eternity/world/map` layout.
`eternity/world/map` contains the world artwork, `eternity.shade` for a live alpha
mask, and draggable `eternity.location` and `eternity.sun` markers controlled by C.
The projection is equirectangular: x = (longitude + 180) / 360 and
y = (90 - latitude) / 180. Shade follows solar elevation, with twilight from
+0.833 to -18 degrees with a smoothstep midnight-blue overlay; it updates every 15 seconds. The low-order solar ephemeris is
intended for daylight visualization, not precision astronomical prediction.

World coastlines derive from Natural Earth's public-domain 1:110m land data,
using the SVG geometry from the neighboring Entrace project with Eternity palettes:
https://www.naturalearthdata.com/downloads/110m-physical-vectors/110m-land/

The saved display mode selects the digital or analogue group for all clocks.
Existing version 1 configuration files default to digital when the mode is absent.

`shared/eternity_widgets.edc` supplies the menu and popup shells, button states, entry
fields, timezone rows, scrollbars, and modal backdrop. These use the `eternity`
Elementary style in a private theme extension. Tabs and action buttons use the
`eternity/tab/*` and `eternity/*` icon styles. Menu choices show an accent underline.
The C popup helper caps the viewport to the available window size and scrolls the
contents when needed; Escape and outside clicks dismiss the overlay.

Fixed geometry scales with Elementary. When changing a theme, preserve the part
names and signals so the existing UI and stored clocks continue to work.

`shared/eternity_alarm.edc` supplies themed editable timer spinners. Each theme has a
matching `<theme>.wav` beside its EDJ, installed
and copied to its own build theme folder by Meson. These original synthesized
chimes repeat every three seconds while ringing. The app terminates playback
immediately when the alarm is stopped or dismissed; switching themes before a
timer expires selects the new theme's chime.

Theme motion follows Eclair's chained `after` programs, using independently owned
Edje image parts rather than mapped clock layers. `eternity_motion_parts.edc` and
`eternity_motion_programs.edc` define three staggered header accents. Every theme
supplies `eternity_motion.svg` plus `MOTION_PERIOD`, `MOTION_DX`, `MOTION_DY`,
`MOTION_DIM`, and `MOTION_LIT`. Case motion responds to `eternity,motion,start` /
`eternity,motion,stop` (source `eternity`); C stops it while iconified or withdrawn.
Clock cards receive `eternity,clock,tick` once per second to fade their accent.
`eternity_alert_parts.edc` and `eternity_alert_programs.edc` add a pulsing highlight
controlled by `eternity,alarm,ring` / `eternity,alarm,quiet` to the case and popup.
Controls use short tint and underline transitions without icon borders.

The Alarm Clock view includes independently armed scheduled-time and countdown
panels. It uses the same themed spinners, buttons, and popup shell. Scheduled times
are resolved against the local calendar (including DST), then persisted as an
absolute deadline; changing the system timezone after arming keeps that instant.

Alarm sounds are original PCM WAV assets (mono, 16-bit, 22.05 kHz). Regenerate all
nine using `python3 data/themes/eternity_sounds.py`; the generator uses only the
standard library and is not a build or runtime dependency. Peaks are normalized
with headroom and note/file boundaries fade to avoid clicks.

| Theme | Alarm sound |
| --- | --- |
| Celestial | Glass chimes |
| Midnight | Ascending bell chimes |
| Porcelain | Bright ceramic bells |
| Undertow | Descending sonar pings with echoes |
| Frequency | Alternating twin-bell ringing |
| Gant | Mechanical bell and striker |
| Folio | Wooden marimba notes |
| Nocturne | Low, lingering harp-like chimes |
| Voltage | Alternating electronic pulses |

The Alarm Clock test button previews the selected theme once without changing
any deadlines. A real alarm interrupts a preview and repeats its sound until
stopped. Playback failures leave the visual alarm active and show an audio error.
