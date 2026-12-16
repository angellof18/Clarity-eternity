project('eternity', 'c', version: '0.1.3', meson_version: '>=0.61',
        default_options: ['c_std=gnu99', 'warning_level=2'])
deps = [dependency('elementary'), dependency('eet'), dependency('ecore-file'), dependency('ecore-evas'), dependency('efreet')]
deps += meson.get_compiler('c').find_library('m')
deps += dependency('intl')
i18n = import('i18n')
conf = configuration_data()
conf.set_quoted('ETERNITY_VERSION', meson.project_version())
conf.set_quoted('ETERNITY_GETTEXT_DOMAIN', meson.project_name())
conf.set_quoted('ETERNITY_LOCALE_DIR', get_option('prefix') / get_option('localedir'))
conf.set_quoted('ETERNITY_DATA_DIR', get_option('prefix') / get_option('datadir') / 'eternity')
conf.set_quoted('ETERNITY_ICON_FILE', get_option('prefix') / get_option('datadir') / 'icons/hicolor/scalable/apps/eternity.svg')
configure_file(output: 'eternity_build.h', configuration: conf)
inc = include_directories('.', 'src/lib')
subdir('po')
subdir('data/themes')
install_subdir('data/zoneinfo', install_dir: get_option('datadir') / 'eternity',
  install_tag: 'tzdata')
subdir('src/evaw')
subdir('src/lib')
subdir('src/bin')
subdir('tests')
i18n.merge_file(input: 'data/eternity.desktop.in', output: 'eternity.desktop',
  type: 'desktop', po_dir: 'po', install: true,
  install_dir: get_option('datadir') / 'applications')
install_data('data/icons/eternity.svg', install_dir: get_option('datadir') / 'icons/hicolor/scalable/apps')
gnome = import('gnome')
gnome.post_install(update_desktop_database: true)
