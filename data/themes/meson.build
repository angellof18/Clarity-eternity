edje_cc = find_program('edje_cc')

shared_dir = meson.current_source_dir() / 'shared'

shared_sources = files([
  'shared/eternity_window_shadow.png',
  'shared/eternity_motion_parts.edc',
  'shared/eternity_motion_programs.edc',
  'shared/eternity_alert_parts.edc',
  'shared/eternity_alert_programs.edc',
  'shared/eternity_common.edc',
  'shared/eternity_widgets.edc',
  'shared/eternity_analogue.edc',
  'shared/eternity_world.edc',
  'shared/eternity_alarm.edc',
  'shared/eternity_hour.svg',
  'shared/eternity_minute.svg',
  'shared/eternity_second.svg',
  'shared/eternity_pin.svg',
])

shared_icons = [
  'menu',
  'minimize',
  'maximize',
  'close',
  'grip',
  'clock',
  'alarm',
  'world',
  'add',
  'info',
  'power',
  'digital',
  'analogue',
  'moon',
  'leaf',
  'play',
  'stop',
  'sun'
]

foreach icon : shared_icons
  shared_sources += files('shared/eternity_icon_' + icon + '.svg')
endforeach

subdir('porcelain')
subdir('undertow')
subdir('voltage')
subdir('elaro-midnight')
subdir('clarity')

install_data('AUTHORS.artwork', 'COPYING.equation', 'COPYING.scribble',
  install_dir: get_option('datadir') / 'eternity/themes')
