custom_target('frequency', input: 'eternity_frequency.edc', output: 'frequency.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_frequency_dial.svg', 'eternity_frequency_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/frequency')
configure_file(input: 'frequency.wav', output: 'frequency.wav', copy: true)
install_data('frequency.wav', install_dir: get_option('datadir') / 'eternity/themes/frequency')
