# SPDX-FileCopyrightText: 2026 Neptuwunium
# SPDX-FileCopyrightText: 2024 Razmoth
#
# SPDX-License-Identifier: MIT

project(
	'UTTDumper',
	'cpp',
	version : '0.1',
	meson_version : '>= 1.3.0',
	default_options : ['warning_level=3', 'cpp_std=c++20'],
)

cc = meson.get_compiler('cpp')

dependencies = [
	dependency('tomlplusplus'),
	dependency('nlohmann_json'),
	dependency('threads'),
]

sources = [
	'src/common_string.cpp',
	'src/dumper.cpp',
	'src/engine.cpp',
	'src/info.cpp',
	'src/init.cpp',
	'src/native_object.cpp',
	'src/rtti.cpp',
	'src/typetree.cpp',
	'src/version.cpp',
]

lib_args = [
	'-DTOML_EXCEPTIONS=1',
]

if host_machine.system() == 'windows'
	sources += ['src/windll.cpp']
else
	sources += ['src/libso.cpp']
endif

if host_machine.system() == 'android'
	dependencies += [cc.find_library('log', required: true)]
	lib_args += ['-DANDROID_TAG="UTTDumper"']
endif

lib = shared_library(
	'UTTDumper',
	sources,
	install : true,
	cpp_args : lib_args,
	include_directories : include_directories('include'),
	gnu_symbol_visibility : 'hidden',
	dependencies : dependencies,
)

install_data('res/config.toml', install_dir: get_option('datadir') / 'UTTDumper')
