custom_target('clarity', input: 'eternity_clarity.edc', output: 'clarity.edj',
  command: [edje_cc, '-id', meson.current_source_dir(), '-id', shared_dir, '@INPUT@', '@OUTPUT@'],
  depend_files: shared_sources + files('eternity_clarity_dial.svg', 'eternity_clarity_world.svg',
    'eternity_panel.svg', 'eternity_button.svg', 'eternity_hover.svg', 'eternity_pressed.svg',
    'eternity_motion.svg', 'eternity_window.svg', 'eternity_outline.svg', 'eternity_header.svg', 'eternity_display.svg',
    'eternity_clarity_card.svg', 'eternity_clarity_card_line.svg'),
  build_by_default: true, install: true,
  install_dir: get_option('datadir') / 'eternity/themes/clarity')
configure_file(input: 'clarity.wav', output: 'clarity.wav', copy: true)
install_data('clarity.wav', install_dir: get_option('datadir') / 'eternity/themes/clarity')
