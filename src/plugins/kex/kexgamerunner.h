//------------------------------------------------------------------------------
// kexgamerunner.h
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
#ifndef DOOMSEEKER_PLUGINS_KEX_KEXGAMERUNNER_H
#define DOOMSEEKER_PLUGINS_KEX_KEXGAMERUNNER_H

#include "serverapi/gameclientrunner.h"
#include <QByteArray>

class KexServer;

class KexGameClientRunner : public GameClientRunner
{
	Q_OBJECT

public:
	explicit KexGameClientRunner(QSharedPointer<KexServer> server);

	static QByteArray damoConfigJson(const KexServer &server);
	static QString damoConfigPathForExecutable(const QString &executablePath);
	static QString damoConfigPathForGameDirectory(const QString &gameDirectory);

protected:
	void createCommandLineArguments();

private:
	QSharedPointer<KexServer> server;

	QString configuredGameDirectory() const;
	bool writeDamoConfig(const QString &configPath);
	bool writeIndexHtmlIfMissing(const QString &configPath);
};

#endif
