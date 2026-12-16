eternity_config_test = executable('eternity-config-test', 'eternity_config_test.c',
  link_with: eternity_core, dependencies: deps, include_directories: inc)
test('configuration and time zones', eternity_config_test,
  env: ['XDG_CONFIG_HOME=' + meson.current_build_dir() / 'config',
        'ETERNITY_ZONEINFO_DIR=' + meson.project_source_root() / 'data/zoneinfo'])
xvfb_run = find_program('xvfb-run', required: false)
if xvfb_run.found()
  test_catalog = custom_target('eternity-test-catalog', input: 'eternity_test.po',
    output: 'eternity-test.mo', command: [find_program('msgfmt'), '--check', '@INPUT@', '-o', '@OUTPUT@'],
    build_by_default: true)
  eternity_ui_test = executable('eternity-ui-test', 'eternity_ui_test.c',
    link_with: eternity_core, dependencies: deps, include_directories: inc)
  ui_test_env = environment()
  ui_test_env.prepend('PATH', meson.project_build_root() / 'src/evaw')
  ui_test_env.set('ETERNITY_ZONEINFO_DIR', meson.project_source_root() / 'data/zoneinfo')
  ui_test_env.set('ETERNITY_THEME_DIR', meson.project_build_root() / 'data/themes')
  ui_test_env.set('XDG_CONFIG_HOME', meson.current_build_dir() / 'ui-config')
  ui_test_env.set('ELM_ENGINE', 'software_x11')
  ui_test_env.set('EINA_LOG_LEVEL', '0')
  ui_test_env.set('ECORE_NO_SYSTEM_MODULES', '1')
  ui_test_env.set('ETERNITY_TEST_CATALOG', test_catalog.full_path())
  test('window, themes and clock actions', xvfb_run,
    args: ['-a', eternity_ui_test],
    depends: evaw,
    env: ui_test_env)
endif
eternity_render_test = executable('eternity-render-test', 'eternity_render_test.c',
  link_with: eternity_core, dependencies: deps, include_directories: inc)
render_themes = []
foreach theme : ['porcelain', 'undertow', 'voltage', 'elaro-midnight']
  render_themes += meson.project_build_root() / 'data/themes' / theme / (theme + '.edj')
endforeach
test('solar position and SVG rendering', eternity_render_test,
  args: render_themes, env: ['EINA_LOG_LEVEL=0', 'ECORE_NO_SYSTEM_MODULES=1',
                            'ETERNITY_ZONEINFO_DIR=' + meson.project_source_root() / 'data/zoneinfo'])
