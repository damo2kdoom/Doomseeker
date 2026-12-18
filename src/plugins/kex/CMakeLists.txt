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

set(PLUGIN_NAME kex)
set(PLUGIN_VERSION 1)
include(../PluginHeader.cmake)

set(KEX_FILES
	kexconfigpage.cpp
	kexcountry.cpp
	kexengineplugin.cpp
	kexgamehost.cpp
	kexgamerunner.cpp
	kexmasterclient.cpp
	kexqospinger.cpp
	kexserver.cpp
	kex.qrc
)

set(HEADER_FILES
	kexconfigpage.h
	kexcountry.h
	kexengineplugin.h
	kexgamehost.h
	kexgamerunner.h
	kexmasterclient.h
	kexqospinger.h
	kexserver.h
)

add_library(${PLUGIN_NAME} MODULE ${KEX_FILES} ${HEADER_FILES})
set_target_properties(${PLUGIN_NAME} PROPERTIES AUTORCC ON)

include(../PluginFooter.cmake)
