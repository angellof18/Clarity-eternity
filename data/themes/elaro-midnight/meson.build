custom_target('elaro-midnight', input: 'eternity_elaro-midnight.edc', output: 'elaro-midnight.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_elaro-midnight_dial.svg', 'eternity_elaro-midnight_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/elaro-midnight')
configure_file(input: 'elaro-midnight.wav', output: 'elaro-midnight.wav', copy: true)
install_data('elaro-midnight.wav', install_dir: get_option('datadir') / 'eternity/themes/elaro-midnight')
