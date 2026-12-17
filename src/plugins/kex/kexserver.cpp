//------------------------------------------------------------------------------
// kexserver.cpp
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
#include "kexserver.h"

#include "kexcountry.h"
#include "kexengineplugin.h"
#include "kexgamerunner.h"
#include "serverapi/playerslist.h"
#include "serverapi/tooltips/tooltipgenerator.h"

#include <QByteArray>
#include <QCryptographicHash>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>

namespace
{
const int MAX_SYNTHETIC_PLAYERS = 512;

QString trimmedString(const QJsonObject &object, const char *key)
{
	return object.value(QLatin1String(key)).toString().trimmed();
}

int boundedCount(const QJsonObject &object, const char *key, int fallback = 0)
{
	const QJsonValue value = object.value(QLatin1String(key));
	if (!value.isDouble())
	{
		return fallback;
	}
	const double number = value.toDouble();
	if (number <= 0.0)
	{
		return 0;
	}
	return static_cast<int>(qBound(0.0, number, static_cast<double>(MAX_SYNTHETIC_PLAYERS)));
}

QStringList stringArray(const QJsonObject &object, const char *key)
{
	QStringList result;
	const QJsonValue value = object.value(QLatin1String(key));
	if (!value.isArray())
	{
		return result;
	}
	for (const QJsonValue &item : value.toArray())
	{
		if (!item.isString())
		{
			continue;
		}
		const QString text = item.toString().trimmed();
		if (!text.isEmpty())
		{
			result << text;
		}
	}
	return result;
}

class KexTooltipGenerator : public TooltipGenerator
{
public:
	explicit KexTooltipGenerator(const ServerCPtr &server)
		: TooltipGenerator(server)
	{
	}

	QString generalInfoHTML() override
	{
		QString html = TooltipGenerator::generalInfoHTML();
		const KexServer *server = static_cast<const KexServer *>(this->server().data());
		if (server == nullptr)
		{
			return html;
		}

		auto addLine = [&html](const QString &label, const QString &value)
		{
			if (value.isEmpty())
			{
				return;
			}
			html += QString("<b>%1:</b> %2\n")
				.arg(label.toHtmlEscaped(), value.toHtmlEscaped());
		};

		addLine(KexServer::tr("Room code"), server->roomCode());
		addLine(KexServer::tr("Game"), server->gameTitle());
		addLine(KexServer::tr("Region"), server->region());
		addLine(KexServer::tr("Azure region"), server->location());
		addLine(KexServer::tr("QoS host"), server->qosHost());
		addLine(KexServer::tr("QoS IP"), server->qosIp());
		if (server->qosPing() > 0)
		{
			addLine(KexServer::tr("Region ping"),
				KexServer::tr("%1 ms").arg(server->qosPing()));
		}
		addLine(KexServer::tr("Mode"), server->gameMode().name());
		if (!server->statusText().isEmpty()
			&& server->statusText().compare(QLatin1String("ok"), Qt::CaseInsensitive) != 0)
		{
			addLine(KexServer::tr("Status"), server->statusText());
		}
		return html;
	}
};
}

KexServer::KexServer(const QHostAddress &address, unsigned short port)
	: Server(address, port),
	m_qosPing(0)
{
	set_customDetails(&KexServer::customDetails);
	set_createSendRequest(&KexServer::createSendRequest);
	set_readRequest(&KexServer::readRequest);
}

void KexServer::refreshApiData()
{
	setPingIsSet(true);
	setPing(m_qosPing);
	refreshStops(Server::RESPONSE_GOOD);
}

void KexServer::setQosPing(unsigned int ping)
{
	m_qosPing = ping;
	refreshApiData();
}

void KexServer::setQosResult(const QString &host, const QString &ip, unsigned int ping)
{
	m_qosHost = host;
	m_qosIp = ip;
	m_qosPing = ping;
	refreshApiData();
}

bool KexServer::apiIdentity(const QJsonObject &entry, QString *id, QString *roomCode)
{
	QString idText = trimmedString(entry, "id");
	QString roomText = trimmedString(entry, "room_code").toUpper();
	if (roomText.isEmpty())
	{
		roomText = idText.toUpper();
	}
	if (idText.isEmpty())
	{
		idText = roomText;
	}
	if (idText.isEmpty())
	{
		return false;
	}
	if (id != nullptr)
	{
		*id = idText;
	}
	if (roomCode != nullptr)
	{
		*roomCode = roomText;
	}
	return true;
}

void KexServer::syntheticEndpoint(const QString &identity, QHostAddress *address,
	unsigned short *port)
{
	const QByteArray digest = QCryptographicHash::hash(
		QByteArrayLiteral("doomseeker-kex:") + identity.toUtf8(),
		QCryptographicHash::Sha1);
	const quint8 b0 = static_cast<quint8>(digest.at(0));
	const quint8 b1 = static_cast<quint8>(digest.at(1));
	const quint8 b2 = static_cast<quint8>(digest.at(2));
	const quint8 b3 = static_cast<quint8>(digest.at(3));

	if (address != nullptr)
	{
		// RFC 5737 ranges keep synthetic addresses out of DNS/IP2C.
		const quint16 index = static_cast<quint16>(
			((static_cast<quint16>(b0) << 8) | static_cast<quint16>(b1))
			% (3u * 254u));
		const quint8 range = static_cast<quint8>(index / 254u);
		const quint8 lastOctet = static_cast<quint8>((index % 254u) + 1u);
		QString addressText;
		switch (range)
		{
		case 0:
			addressText = QString("192.0.2.%1").arg(lastOctet);
			break;
		case 1:
			addressText = QString("198.51.100.%1").arg(lastOctet);
			break;
		default:
			addressText = QString("203.0.113.%1").arg(lastOctet);
			break;
		}
		*address = QHostAddress(addressText);
	}
	if (port != nullptr)
	{
		const quint16 rawPort = static_cast<quint16>((static_cast<quint16>(b2) << 8)
			| static_cast<quint16>(b3));
		*port = static_cast<unsigned short>(rawPort == 0 ? 65535u : rawPort);
	}
}

GameMode KexServer::gameModeForApiName(const QString &modeName)
{
	const QString normalized = modeName.trimmed();
	if (normalized.compare(QLatin1String("cooperative"), Qt::CaseInsensitive) == 0
		|| normalized.compare(QLatin1String("co-op"), Qt::CaseInsensitive) == 0
		|| normalized.compare(QLatin1String("coop"), Qt::CaseInsensitive) == 0)
	{
		return GameMode::mkCooperative();
	}
	if (normalized.compare(QLatin1String("deathmatch"), Qt::CaseInsensitive) == 0
		|| normalized.compare(QLatin1String("dm"), Qt::CaseInsensitive) == 0)
	{
		return GameMode::mkDeathmatch();
	}
	if (normalized.isEmpty())
	{
		return GameMode::mkUnknown();
	}
	return GameMode::ffaGame(1, normalized);
}

bool KexServer::isKnownBaseIwad(const QString &wadName)
{
	static const char *const known[] = {
		"doom.wad",
		"doom1.wad",
		"doom2.wad",
		"doom2f.wad",
		"plutonia.wad",
		"tnt.wad",
		"freedoom1.wad",
		"freedoom2.wad",
	};
	const QString lower = wadName.trimmed().toLower();
	for (const char *candidate : known)
	{
		if (lower == QLatin1String(candidate))
		{
			return true;
		}
	}
	return false;
}

bool KexServer::isUuidWadName(const QString &wadName)
{
	static const QRegularExpression uuidPattern(QStringLiteral(
		"[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}"));
	const QString fileName = QFileInfo(wadName.trimmed()).fileName();
	return uuidPattern.match(fileName).hasMatch();
}

bool KexServer::applyApiEntry(const QJsonObject &entry)
{
	const QJsonValue sourceValue = entry.value(QLatin1String("source"));
	if (sourceValue.isString())
	{
		const QString source = sourceValue.toString().trimmed();
		if (!source.isEmpty()
			&& source.compare(QLatin1String("nightdive"), Qt::CaseInsensitive) != 0)
		{
			return false;
		}
	}

	QString id;
	QString room;
	if (!apiIdentity(entry, &id, &room))
	{
		return false;
	}
	m_apiId = id;
	m_roomCode = room;

	m_gameTitle = trimmedString(entry, "game");
	m_region = trimmedString(entry, "region");
	m_location = trimmedString(entry, "location");
	m_statusText = trimmedString(entry, "status");
	m_qosPing = 0;
	m_qosHost.clear();
	m_qosIp.clear();

	QString name = trimmedString(entry, "name");
	if (name.isEmpty())
	{
		name = m_gameTitle;
	}
	if (name.isEmpty())
	{
		name = m_roomCode;
	}
	setName(name);
	setGameVersion(trimmedString(entry, "version"));
	setGameMode(gameModeForApiName(trimmedString(entry, "mode")));
	setMap(trimmedString(entry, "map"));
	setCountry(KexCountry::normalizeAlpha3(trimmedString(entry, "country_alpha3")));

	const QJsonValue lockedValue = entry.value(QLatin1String("locked"));
	setLocked(lockedValue.isBool() && lockedValue.toBool());
	setLockedInGame(false);

	QStringList wads = stringArray(entry, "wads");
	m_mods.clear();
	for (const QString &wad : wads)
	{
		if (isUuidWadName(wad))
		{
			m_mods << wad;
		}
	}
	QString iwad = trimmedString(entry, "iwad");
	if (iwad.isEmpty())
	{
		for (const QString &wad : wads)
		{
			if (isKnownBaseIwad(wad))
			{
				iwad = wad;
				break;
			}
		}
	}
	setIwad(iwad);
	clearWads();
	for (const QString &wad : wads)
	{
		if (!iwad.isEmpty() && wad.compare(iwad, Qt::CaseInsensitive) == 0)
		{
			continue;
		}
		addWad(PWad(wad));
	}

	const int players = boundedCount(entry, "players", 0);
	const int bots = boundedCount(entry, "bots", 0);
	const int spectators = boundedCount(entry, "spectators", 0);
	int maxPlayers = boundedCount(entry, "max_players", players);
	if (maxPlayers == 0 && (players + bots + spectators) > 0)
	{
		maxPlayers = qMin(players + bots + spectators, MAX_SYNTHETIC_PLAYERS);
	}
	maxPlayers = qBound(0, maxPlayers, 65535);
	setMaxClients(static_cast<unsigned short>(maxPlayers));
	setMaxPlayers(static_cast<unsigned short>(maxPlayers));

	clearPlayersList();
	for (int i = 0; i < players; ++i)
	{
		addPlayer(Player(tr("Player %1").arg(i + 1), 0, 0));
	}
	for (int i = 0; i < bots; ++i)
	{
		addPlayer(Player(tr("Bot %1").arg(i + 1), 0, 0, Player::TEAM_NONE, false, true));
	}
	for (int i = 0; i < spectators; ++i)
	{
		addPlayer(Player(tr("Spectator %1").arg(i + 1), 0, 0, Player::TEAM_NONE, true, false));
	}

	setPingIsSet(true);
	setPing(0);
	return true;
}

QString KexServer::customDetails()
{
	QStringList rows;
	auto addRow = [&rows](const QString &label, const QString &value)
	{
		if (value.isEmpty())
		{
			return;
		}
		rows << QString("<li><b>%1:</b> %2</li>")
			.arg(label.toHtmlEscaped(), value.toHtmlEscaped());
	};

	addRow(tr("Room code"), m_roomCode);
	addRow(tr("Game"), m_gameTitle);
	addRow(tr("Region"), m_region);
	addRow(tr("Azure region"), m_location);
	addRow(tr("QoS host"), m_qosHost);
	addRow(tr("QoS IP"), m_qosIp);
	if (m_qosPing > 0)
	{
		addRow(tr("Region ping"), tr("%1 ms").arg(m_qosPing));
	}
	if (!m_statusText.isEmpty()
		&& m_statusText.compare(QLatin1String("ok"), Qt::CaseInsensitive) != 0)
	{
		addRow(tr("Status"), m_statusText);
	}
	if (rows.isEmpty())
	{
		return QString();
	}
	return QStringLiteral("<ul>%1</ul>").arg(rows.join(QString()));
}

EnginePlugin *KexServer::plugin() const
{
	return KexEnginePlugin::staticInstance();
}

GameClientRunner *KexServer::gameRunner()
{
	return new KexGameClientRunner(self().toStrongRef().staticCast<KexServer>());
}

TooltipGenerator *KexServer::tooltipGenerator() const
{
	return new KexTooltipGenerator(self());
}

QByteArray KexServer::createSendRequest()
{
	return QByteArray();
}

Server::Response KexServer::readRequest(const QByteArray &data)
{
	Q_UNUSED(data);
	return RESPONSE_BAD;
}
