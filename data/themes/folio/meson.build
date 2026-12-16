custom_target('folio', input: 'eternity_folio.edc', output: 'folio.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_folio_dial.svg', 'eternity_folio_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/folio')
configure_file(input: 'folio.wav', output: 'folio.wav', copy: true)
install_data('folio.wav', install_dir: get_option('datadir') / 'eternity/themes/folio')
