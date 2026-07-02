
project('serenitty', ['cpp', 'objc', 'objcpp'],
	version : '0.1',
	default_options : ['cpp_std=c++17'])

inc = include_directories('include')

srcs = [
	'src/app.cpp',
	'src/config.cpp',
	'src/cursor.cpp',
	'src/main.cpp',
	'src/parser.cpp',
	'src/pty.cpp',
	'src/renderer.cpp',
	'src/screen.cpp',
	'src/terminal.cpp',
	'src/theme.cpp',
	'src/window.cpp'
]

if host_machine.system() == 'darwin'
	srcs += ['src/osx_window.mm']
	link_args = ['-framework', 'AppKit', '-framework', 'CoreText', '-framework', 'Foundation']
else
	link_args = []
endif

executable('serenitty', srcs,
	include_directories : inc,
	link_args : link_args,
	install : false)
