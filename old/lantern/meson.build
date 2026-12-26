project('lantern', 'c', version: '0.1.0', default_options: ['c_std=gnu11', 'warning_level=2', 'buildtype=release'])
add_project_arguments('-Wno-unused-parameter', '-Wno-format-truncation', '-Wno-missing-field-initializers', language: 'c')
cc = meson.get_compiler('c')
m = cc.find_library('m')
wlroots = dependency('wlroots-0.19')
# the protocol headers wlroots' own headers include, made here from wayland-protocols
protocols = dependency('wayland-protocols').get_variable('pkgdatadir')
scanner = find_program(dependency('wayland-scanner', native: true).get_variable('wayland_scanner'))
proto_h = []
foreach p : [['stable/xdg-shell/xdg-shell.xml', 'xdg-shell-protocol.h']]
  proto_h += custom_target(p[1], input: protocols / p[0], output: p[1], command: [scanner, 'server-header', '@INPUT@', '@OUTPUT@'])
endforeach
executable('lantern', 'src/lantern.c', proto_h,
  dependencies: [wlroots, dependency('wayland-server'), dependency('xkbcommon'), dependency('libinput')], install: true)
executable('lantern-menu', 'src/menu.c', 'src/conf.c',
  dependencies: [dependency('sdl3'), dependency('gl'), dependency('threads'), m], install: true)
install_data('lantern.conf', install_dir: get_option('datadir') / 'lantern')
install_subdir('docs', install_dir: get_option('datadir') / 'lantern' / 'info', strip_directory: true)
