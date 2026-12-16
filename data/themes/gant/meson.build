custom_target('gant', input: 'eternity_gant.edc', output: 'gant.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_gant_dial.svg', 'eternity_gant_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/gant')
configure_file(input: 'gant.wav', output: 'gant.wav', copy: true)
install_data('gant.wav', install_dir: get_option('datadir') / 'eternity/themes/gant')
