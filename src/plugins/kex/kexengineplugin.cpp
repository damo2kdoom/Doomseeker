//------------------------------------------------------------------------------
// kexengineplugin.cpp
//------------------------------------------------------------------------------
//
// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 2.1 of the License, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with this library; if not, write to the Free Software
// Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
// 02110-1301  USA
//
//------------------------------------------------------------------------------
#include "kexengineplugin.h"

#include "ini/ini.h"
#include "ini/inivariable.h"
#include "kexconfigpage.h"
#include "kexgamehost.h"
#include "kexmasterclient.h"
#include "kexserver.h"

namespace
{
class KexAboutProvider : public TextProvider
{
	Q_OBJECT

public:
	QString provide() override
	{
		QString aboutDescription = tr("DOOM + DOOM II (KEX) - Doomseeker plugin\n\n");
		aboutDescription += tr(
			"Server lists are fetched from the unauthenticated REST API at "
			"classicdoomonline.fyi. Server details are read from that list; "
			"UDP server queries are not used.\n\n");
		aboutDescription += tr(
			"Joining a room writes menu/damo_config.js next to the configured "
			"DOOM executable and launches the game.\n\n");
		aboutDescription += tr(
			"This plugin is distributed under the terms of the LGPL v2.1 or later.\n\n");
		return aboutDescription;
	}
};
}

INSTALL_PLUGIN(KexEnginePlugin)

KexEnginePlugin::KexEnginePlugin()
{
	const // clear warnings
	#include "kex.xpm"

	init("DOOM + DOOM II", kex_xpm,
		EP_Author, "The Doomseeker Team",
		EP_Version, PLUGIN_VERSION,
		EP_AboutProvider, new KexAboutProvider,

		EP_DefaultMaster, "classicdoomonline.fyi:443",
		EP_DefaultServerPort, 10666,
		EP_MasterClient, new KexMasterClient(),
		EP_RefreshThreshold, 255u,
		EP_ClientOnly,
		EP_ClientExeName, "DOOM.exe",
		EP_GameFileSearchSuffixes,
			"DOOM + DOOM II;DOOM + DOOM II/rerelease;DOOM + DOOM II (KEX);rerelease",
		EP_NoIwad,
		EP_NoMapList,
		EP_NoClientSlots,
		EP_NoPlayerSlots,
		EP_DontCreateDMFlagsPagesAutomatic,
		EP_CanonicalName, "kex",
		EP_URLScheme, "kex",
		EP_Done
	);
}

ConfigPage *KexEnginePlugin::configuration(QWidget *parent)
{
	return new KexConfigPage(staticInstance(), *data()->pConfig, parent);
}

void KexEnginePlugin::setupConfig(IniSection &config)
{
	config.createSetting("GameDirectory", QString());
}

GameHost *KexEnginePlugin::gameHost()
{
	return new KexGameHost();
}

QList<GameMode> KexEnginePlugin::gameModes() const
{
	QList<GameMode> modes;
	modes << GameMode::mkCooperative();
	modes << GameMode::mkDeathmatch();
	return modes;
}

ServerPtr KexEnginePlugin::mkServer(const QHostAddress &address, unsigned short port) const
{
	return ServerPtr(new KexServer(address, port));
}

#include "kexengineplugin.moc"
