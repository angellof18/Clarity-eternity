custom_target('voltage', input: 'eternity_voltage.edc', output: 'voltage.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_voltage_dial.svg', 'eternity_voltage_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/voltage')
configure_file(input: 'voltage.wav', output: 'voltage.wav', copy: true)
install_data('voltage.wav', install_dir: get_option('datadir') / 'eternity/themes/voltage')
