//------------------------------------------------------------------------------
// kexgamerunner.cpp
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
#include "kexgamerunner.h"

#include "ini/ini.h"
#include "ini/inivariable.h"
#include "kexserver.h"
#include "log.h"
#include "plugins/engineplugin.h"
#include "serverapi/exefile.h"
#include "serverapi/message.h"
#include "templatedpathresolver.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QScopedPointer>

KexGameClientRunner::KexGameClientRunner(QSharedPointer<KexServer> server)
	: GameClientRunner(server),
	server(server)
{
	set_createCommandLineArguments(&KexGameClientRunner::createCommandLineArguments);
}

namespace
{
QString jsStringLiteral(const QString &value)
{
	QJsonArray array;
	array.append(value);
	const QByteArray json = QJsonDocument(array).toJson(QJsonDocument::Compact);
	// Remove array brackets.
	return QString::fromUtf8(json.mid(1, json.size() - 2));
}
}

QByteArray KexGameClientRunner::damoConfigJson(const KexServer &server)
{
	QStringList mods;
	for (const QString &mod : server.mods())
	{
		mods << jsStringLiteral(mod);
	}

	const QString script = QStringLiteral(
		"window.DAMO_CONFIG = {\n"
		"  roomcode: %1,\n"
		"  connectionstring: \"\",\n"
		"  mods: [%2]\n"
		"};\n")
		.arg(jsStringLiteral(server.roomCode()), mods.join(QStringLiteral(", ")));
	return script.toUtf8();
}

QString KexGameClientRunner::damoConfigPathForGameDirectory(const QString &gameDirectory)
{
	return QDir(gameDirectory.trimmed()).filePath(QStringLiteral("menu/damo_config.js"));
}

QString KexGameClientRunner::damoConfigPathForExecutable(const QString &executablePath)
{
	const QFileInfo info(executablePath.trimmed());
	return damoConfigPathForGameDirectory(info.absolutePath());
}

QString KexGameClientRunner::configuredGameDirectory() const
{
	const EnginePlugin *plugin = server->plugin();
	if (plugin == nullptr || plugin->data()->pConfig == nullptr)
	{
		return QString();
	}
	const QString configured =
		plugin->data()->pConfig->value("GameDirectory").toString().trimmed();
	if (configured.isEmpty())
	{
		return QString();
	}
	return gDoomseekerTemplatedPathResolver().resolve(configured);
}

bool KexGameClientRunner::writeDamoConfig(const QString &configPath)
{
	const QFileInfo configInfo(configPath);
	const QString menuDir = configInfo.absolutePath();
	if (!QDir().mkpath(menuDir))
	{
		JoinError error(JoinError::ConfigurationError);
		error.setError(tr("Could not create the DOOM + DOOM II menu directory:\n%1")
			.arg(QDir::toNativeSeparators(menuDir)));
		setJoinError(error);
		return false;
	}

	QFile file(configPath);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
	{
		JoinError error(JoinError::ConfigurationError);
		error.setError(tr("Could not write the DOOM + DOOM II launch configuration:\n%1\n%2")
			.arg(QDir::toNativeSeparators(configPath), file.errorString()));
		setJoinError(error);
		return false;
	}

	const QByteArray data = damoConfigJson(*server);
	const qint64 written = file.write(data);
	const bool flushOk = written == data.size() && file.flush();
	if (!flushOk)
	{
		const QString errorString = file.errorString();
		file.close();
		JoinError error(JoinError::ConfigurationError);
		error.setError(tr("Could not write the DOOM + DOOM II launch configuration:\n%1\n%2")
			.arg(QDir::toNativeSeparators(configPath), errorString));
		setJoinError(error);
		return false;
	}
	file.close();
	gLog << tr("Wrote DOOM + DOOM II launch configuration to \"%1\" (%2 bytes):\n%3")
		.arg(QDir::toNativeSeparators(configPath))
		.arg(written)
		.arg(QString::fromUtf8(data));
	return true;
}

bool KexGameClientRunner::writeIndexHtmlIfMissing(const QString &configPath)
{
	const QString menuDir = QFileInfo(configPath).absolutePath();
	const QString indexPath = QDir(menuDir).filePath(QStringLiteral("index.html"));
	if (QFileInfo::exists(indexPath))
	{
		return true;
	}

	QFile resource(QStringLiteral(":/kex/menu/index.html"));
	if (!resource.open(QIODevice::ReadOnly))
	{
		JoinError error(JoinError::ConfigurationError);
		error.setError(tr("Could not read the bundled DOOM + DOOM II menu file."));
		setJoinError(error);
		return false;
	}
	const QByteArray data = resource.readAll();
	resource.close();

	QSaveFile file(indexPath);
	if (!file.open(QIODevice::WriteOnly))
	{
		JoinError error(JoinError::ConfigurationError);
		error.setError(tr("Could not write the DOOM + DOOM II menu file:\n%1\n%2")
			.arg(QDir::toNativeSeparators(indexPath), file.errorString()));
		setJoinError(error);
		return false;
	}
	const qint64 written = file.write(data);
	if (written != data.size() || !file.commit())
	{
		const QString errorString = file.errorString();
		JoinError error(JoinError::ConfigurationError);
		error.setError(tr("Could not write the DOOM + DOOM II menu file:\n%1\n%2")
			.arg(QDir::toNativeSeparators(indexPath), errorString));
		setJoinError(error);
		return false;
	}
	gLog << tr("Wrote DOOM + DOOM II menu file to \"%1\" (%2 bytes)")
		.arg(QDir::toNativeSeparators(indexPath))
		.arg(written);
	return true;
}

void KexGameClientRunner::createCommandLineArguments()
{
	addGamePaths();
	if (joinError().type() != JoinError::NoError)
	{
		return;
	}

	QScopedPointer<ExeFile> exeFile(server->clientExe());
	Message message;
	const QString executablePath = exeFile->pathToExe(message);
	if (executablePath.isEmpty())
	{
		JoinError error(JoinError::ConfigurationError);
		error.setError(message.contents().isEmpty()
			? tr("Could not determine the DOOM + DOOM II executable path.")
			: message.contents());
		setJoinError(error);
		return;
	}

	QString configPath = damoConfigPathForExecutable(executablePath);
	const QString gameDirectory = configuredGameDirectory();
	if (!gameDirectory.isEmpty())
	{
		if (!QDir(gameDirectory).exists())
		{
			JoinError error(JoinError::ConfigurationError);
			error.setError(tr("The configured DOOM + DOOM II game directory does not exist:\n%1")
				.arg(QDir::toNativeSeparators(gameDirectory)));
			setJoinError(error);
			return;
		}
		configPath = damoConfigPathForGameDirectory(gameDirectory);
	}
	else
	{
		gLog << tr("DOOM + DOOM II game directory is not configured; using the executable's directory.");
	}
	if (!writeDamoConfig(configPath))
	{
		return;
	}
	if (!writeIndexHtmlIfMissing(configPath))
	{
		return;
	}

	addCustomParameters();
}
