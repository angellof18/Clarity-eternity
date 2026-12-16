evaw_sources = ['wav_main.c', 'wav_log.c', 'wav_map.c']
evaw_cc = meson.get_compiler('c')
evaw_os = host_machine.system()
evaw_deps = []

if evaw_os == 'linux'
  evaw_sources += 'wav_audio_alsa.c'
  evaw_deps += [dependency('alsa')]
elif evaw_os == 'windows'
  evaw_sources += 'wav_audio_wasapi.c'
  evaw_deps += [evaw_cc.find_library('ole32'), evaw_cc.find_library('uuid')]
elif evaw_os == 'darwin'
  evaw_sources += 'wav_audio_coreaudio.c'
  evaw_deps += [dependency('appleframeworks', modules: ['AudioToolbox', 'CoreFoundation'])]
elif evaw_os == 'freebsd'
  evaw_sources += 'wav_audio_oss.c'
elif evaw_os == 'openbsd'
  evaw_sources += 'wav_audio_sndio.c'
  evaw_deps += [evaw_cc.find_library('sndio')]
elif evaw_os in ['dragonfly', 'netbsd']
  evaw_sources += 'wav_audio_sndio.c'
  evaw_deps += [evaw_cc.find_library('sndio')]
elif evaw_os == 'sunos'
  evaw_sources += 'wav_audio_libaudio.c'
  evaw_deps += [evaw_cc.find_library('audio')]
else
  error('evaw has no audio backend for ' + evaw_os)
endif

evaw = executable('evaw', evaw_sources,
  dependencies: evaw_deps,
  override_options: ['c_std=gnu11'],
  install: true
)

install_data('LICENSE', 'COPYING.LGPL-2.1',
install_dir: get_option('datadir') / 'doc' / 'eternity' / 'evaw')
