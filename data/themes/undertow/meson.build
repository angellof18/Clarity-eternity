custom_target('undertow', input: 'eternity_undertow.edc', output: 'undertow.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_undertow_dial.svg', 'eternity_undertow_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/undertow')
configure_file(input: 'undertow.wav', output: 'undertow.wav', copy: true)
install_data('undertow.wav', install_dir: get_option('datadir') / 'eternity/themes/undertow')
