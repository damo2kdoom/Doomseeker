#------------------------------------------------------------------------------
# CMakeLists.txt
#------------------------------------------------------------------------------
# This library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# This library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public
# License along with this library; if not, write to the Free Software
# Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
# 02110-1301  USA
#------------------------------------------------------------------------------
# Copyright (C) 2026 "Zalewa" <zalewapl@gmail.com>
#------------------------------------------------------------------------------

# Compile plugin sources directly for unit tests.
set(kex_plugin_sources
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexconfigpage.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexconfigpage.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexcountry.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexcountry.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexengineplugin.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexengineplugin.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexgamehost.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexgamehost.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexgamerunner.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexgamerunner.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexmasterclient.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexmasterclient.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexqospinger.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexqospinger.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexserver.cpp"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kexserver.h"
	"${Doomseeker_SOURCE_DIR}/src/plugins/kex/kex.qrc"
)

add_plugin_unit_test(kex kexserver SOURCES ${kex_plugin_sources})
target_compile_definitions(unit_test_plugins_kex_kexserver PRIVATE DOOMSEEKER_STATIC_PLUGINS)
