custom_target('midnight', input: 'eternity_midnight.edc', output: 'midnight.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_midnight_dial.svg', 'eternity_midnight_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/midnight')
configure_file(input: 'midnight.wav', output: 'midnight.wav', copy: true)
install_data('midnight.wav', install_dir: get_option('datadir') / 'eternity/themes/midnight')
