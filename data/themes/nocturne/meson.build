custom_target('nocturne', input: 'eternity_nocturne.edc', output: 'nocturne.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_nocturne_dial.svg', 'eternity_nocturne_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_header.svg', 'eternity_display.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/nocturne')
configure_file(input: 'nocturne.wav', output: 'nocturne.wav', copy: true)
install_data('nocturne.wav', install_dir: get_option('datadir') / 'eternity/themes/nocturne')
