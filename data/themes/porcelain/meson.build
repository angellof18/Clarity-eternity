custom_target('porcelain', input: 'eternity_porcelain.edc', output: 'porcelain.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_porcelain_dial.svg', 'eternity_porcelain_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/porcelain')
configure_file(input: 'porcelain.wav', output: 'porcelain.wav', copy: true)
install_data('porcelain.wav', install_dir: get_option('datadir') / 'eternity/themes/porcelain')
