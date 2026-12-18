//------------------------------------------------------------------------------
// tst_kexserver.cpp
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
#include "kexcountry.h"
#include "kexgamerunner.h"
#include "kexmasterclient.h"
#include "kexqospinger.h"
#include "kexserver.h"

#include "configuration/doomseekerconfig.h"
#include "datapaths.h"
#include "serverapi/playerslist.h"
#include <QDir>
#include <QFile>
#include <QScopedValueRollback>
#include <QStandardPaths>
#include <QUrlQuery>
#include <QtTest>

namespace
{
const char *const sampleResponse =
	"{\n"
	"\t\"generated_at\": 1797348106,\n"
	"\t\"servers\": [\n"
	"\t\t{\n"
	"\t\t\t\"source\": \"nightdive\",\n"
	"\t\t\t\"status\": \"ok\",\n"
	"\t\t\t\"id\": \"HKRY\",\n"
	"\t\t\t\"name\": \"Ok Doomer [Sunder 2512 [Multiplayer]] - Room code: HKRY\",\n"
	"\t\t\t\"version\": \"4.3.osiris2\",\n"
	"\t\t\t\"game\": \"Sunder 2512 [Multiplayer]\",\n"
	"\t\t\t\"iwad\": null,\n"
	"\t\t\t\"mode\": \"Cooperative\",\n"
	"\t\t\t\"map\": \"Sunder [15]: Babylon's Chimera\",\n"
	"\t\t\t\"players\": 4,\n"
	"\t\t\t\"spectators\": 2,\n"
	"\t\t\t\"bots\": 1,\n"
	"\t\t\t\"max_players\": 32,\n"
	"\t\t\t\"country\": \"NL\",\n"
	"\t\t\t\"country_alpha3\": \"NLD\",\n"
	"\t\t\t\"region\": \"Europe\",\n"
	"\t\t\t\"location\": \"WestEurope\",\n"
	"\t\t\t\"locked\": null,\n"
	"\t\t\t\"wads\": [\"id24res.wad\", \"doom2.wad\", \"mod.wad\", \"212c8110-1190-425b-8bf2-37cb1666164a.wad\"],\n"
	"\t\t\t\"room_code\": \"HKRY\"\n"
	"\t\t},\n"
	"\t\t{\n"
	"\t\t\t\"source\": \"zandronum\",\n"
	"\t\t\t\"status\": \"ok\",\n"
	"\t\t\t\"id\": \"ZZZZ\",\n"
	"\t\t\t\"name\": \"Not a KEX server\",\n"
	"\t\t\t\"version\": \"3.1\",\n"
	"\t\t\t\"game\": \"Doom\",\n"
	"\t\t\t\"mode\": \"Cooperative\",\n"
	"\t\t\t\"map\": \"MAP01\",\n"
	"\t\t\t\"players\": 1,\n"
	"\t\t\t\"max_players\": 16,\n"
	"\t\t\t\"country\": \"US\",\n"
	"\t\t\t\"region\": \"North America\",\n"
	"\t\t\t\"wads\": [\"doom2.wad\"],\n"
	"\t\t\t\"room_code\": \"ZZZZ\"\n"
	"\t\t},\n"
	"\t\t{\"source\": \"nightdive\", \"name\": \"Missing identity\"},\n"
	"\t\t{\n"
	"\t\t\t\"source\": \"nightdive\",\n"
	"\t\t\t\"status\": \"ok\",\n"
	"\t\t\t\"id\": \"RRJC\",\n"
	"\t\t\t\"name\": \"franisie [DOOM] - Room code: RRJC\",\n"
	"\t\t\t\"version\": \"4.3.osiris2\",\n"
	"\t\t\t\"game\": \"DOOM\",\n"
	"\t\t\t\"iwad\": null,\n"
	"\t\t\t\"mode\": \"Deathmatch\",\n"
	"\t\t\t\"map\": \"E2M9: Fortress of Mystery\",\n"
	"\t\t\t\"players\": 1,\n"
	"\t\t\t\"spectators\": null,\n"
	"\t\t\t\"bots\": null,\n"
	"\t\t\t\"max_players\": 16,\n"
	"\t\t\t\"country\": \"US\",\n"
	"\t\t\t\"country_alpha3\": \"USA\",\n"
	"\t\t\t\"region\": \"North America\",\n"
	"\t\t\t\"location\": \"EastUs\",\n"
	"\t\t\t\"locked\": null,\n"
	"\t\t\t\"wads\": [\"doom.wad\"],\n"
	"\t\t\t\"room_code\": \"RRJC\"\n"
	"\t\t}\n"
	"\t]\n"
	"}";

QList<ServerPtr> parseSample()
{
	QList<ServerPtr> servers;
	QString error;
	if (!KexMasterClient::parseServerListResponse(
			QByteArray(sampleResponse), &servers, &error))
	{
		qWarning("Unexpected parse error: %s", qPrintable(error));
	}
	return servers;
}
}

class TestKexServer : public QObject
{
	Q_OBJECT

private slots:
	void initTestCase();
	void parseServerList();
	void parseServerListRejectsMalformed_data();
	void parseServerListRejectsMalformed();
	void alpha3Normalization_data();
	void alpha3Normalization();
	void apiUrl();
	void qosConfiguration();
	void launchConfiguration();
};

void TestKexServer::initTestCase()
{
	QStandardPaths::setTestModeEnabled(true);
	DataPaths::initDefault(false);
}

void TestKexServer::parseServerList()
{
	const QScopedValueRollback<bool> disableLookup(gConfig.doomseeker.bLookupHosts, false);

	QList<ServerPtr> servers;
	QString error;
	QVERIFY(KexMasterClient::parseServerListResponse(
		QByteArray(sampleResponse), &servers, &error));
	QVERIFY(error.isEmpty());

	QCOMPARE(servers.size(), 2);
	QCOMPARE(servers[0].dynamicCast<KexServer>().data() != nullptr, true);
	QCOMPARE(servers[1].dynamicCast<KexServer>().data() != nullptr, true);

	auto *first = static_cast<KexServer *>(servers[0].data());
	QCOMPARE(first->name(), QString("Ok Doomer [Sunder 2512 [Multiplayer]] - Room code: HKRY"));
	QCOMPARE(first->gameVersion(), QString("4.3.osiris2"));
	QCOMPARE(first->map(), QString("Sunder [15]: Babylon's Chimera"));
	QCOMPARE(first->gameMode().index(), static_cast<int>(GameMode::SGM_Cooperative));
	QCOMPARE(first->country(), QString("NLD"));
	QCOMPARE(first->iwad(), QString("doom2.wad"));
	QCOMPARE(first->numWads(), 3);
	QCOMPARE(first->wad(0).name(), QString("id24res.wad"));
	QCOMPARE(first->wad(1).name(), QString("mod.wad"));
	QCOMPARE(first->wad(2).name(), QString("212c8110-1190-425b-8bf2-37cb1666164a.wad"));
	QCOMPARE(first->mods(), QStringList{"212c8110-1190-425b-8bf2-37cb1666164a.wad"});
	QCOMPARE(first->roomCode(), QString("HKRY"));
	QCOMPARE(first->gameTitle(), QString("Sunder 2512 [Multiplayer]"));
	QCOMPARE(first->region(), QString("Europe"));
	QCOMPARE(first->location(), QString("WestEurope"));
	QCOMPARE(first->maxClients(), quint16(32));
	QCOMPARE(first->maxPlayers(), quint16(32));
	QCOMPARE(first->players().numClients(), 4);
	QCOMPARE(first->players().numBots(), 0);
	QCOMPARE(first->players().numSpectators(), 0);
	QCOMPARE(first->ping(), 0u);
	QCOMPARE(first->lastResponse(), Server::RESPONSE_GOOD);
	QVERIFY(first->isKnown());
	QVERIFY(first->timeMsSinceLastRefresh() >= 0);
	const QString firstAddress = first->address().toString();
	QVERIFY(firstAddress.startsWith("192.0.2.")
		|| firstAddress.startsWith("198.51.100.")
		|| firstAddress.startsWith("203.0.113."));
	QVERIFY(first->port() != 0);
	QVERIFY(!gConfig.doomseeker.bLookupHosts);

	QVERIFY(first->customDetails().isEmpty());

	first->setQosResult("mpsqosprod.westeurope.cloudapp.azure.com", "48.217.192.70", 37);
	QCOMPARE(first->ping(), 37u);
	QCOMPARE(first->qosPing(), 37u);
	QCOMPARE(first->qosHost(), QString("mpsqosprod.westeurope.cloudapp.azure.com"));
	QCOMPARE(first->qosIp(), QString("48.217.192.70"));
	first->refreshApiData();
	QCOMPARE(first->ping(), 37u);

	auto *second = static_cast<KexServer *>(servers[1].data());
	QCOMPARE(second->gameMode().index(), static_cast<int>(GameMode::SGM_Deathmatch));
	QCOMPARE(second->country(), QString("USA"));
	QCOMPARE(second->location(), QString("EastUs"));
	QCOMPARE(second->iwad(), QString("doom.wad"));
	QCOMPARE(second->numWads(), 0);
	QCOMPARE(second->mods(), QStringList());
	QCOMPARE(second->roomCode(), QString("RRJC"));
	QVERIFY(second->address() != first->address() || second->port() != first->port());

	const QList<ServerPtr> reparsed = parseSample();
	QCOMPARE(reparsed.size(), 2);
	QCOMPARE(reparsed[0]->address(), first->address());
	QCOMPARE(reparsed[0]->port(), first->port());
}

void TestKexServer::parseServerListRejectsMalformed_data()
{
	QTest::addColumn<QByteArray>("data");
	QTest::addColumn<bool>("expectedOk");

	QTest::newRow("empty") << QByteArray() << false;
	QTest::newRow("truncated") << QByteArray("{\"servers\":[") << false;
	QTest::newRow("not-object") << QByteArray("[]") << false;
	QTest::newRow("missing-servers") << QByteArray("{}") << false;
	QTest::newRow("servers-not-array") << QByteArray("{\"servers\":{}}") << false;
	QTest::newRow("empty-list") << QByteArray("{\"servers\":[]}") << true;
	QTest::newRow("invalid-entries")
		<< QByteArray("{\"servers\":[null,42,{\"id\":\"\"},{\"source\":\"other\",\"id\":\"ABCD\"}]}")
		<< true;
}

void TestKexServer::parseServerListRejectsMalformed()
{
	QFETCH(QByteArray, data);
	QFETCH(bool, expectedOk);
	QList<ServerPtr> servers;
	QString error;

	const bool ok = KexMasterClient::parseServerListResponse(data, &servers, &error);

	QCOMPARE(ok, expectedOk);
	if (expectedOk)
	{
		QVERIFY(servers.isEmpty());
		QVERIFY(error.isEmpty());
	}
	else
	{
		QVERIFY(!error.isEmpty());
	}
}

void TestKexServer::alpha3Normalization_data()
{
	QTest::addColumn<QString>("input");
	QTest::addColumn<QString>("expected");

	QTest::newRow("alpha3") << "NLD" << "NLD";
	QTest::newRow("alpha3-lower") << "deu" << "DEU";
	QTest::newRow("alpha3-whitespace") << "  gbr " << "GBR";
	QTest::newRow("too-short") << "US" << "XUN";
	QTest::newRow("invalid") << "U1A" << "XUN";
	QTest::newRow("empty") << "" << "XUN";
}

void TestKexServer::alpha3Normalization()
{
	QFETCH(QString, input);
	QFETCH(QString, expected);

	const QString result = KexCountry::normalizeAlpha3(input);

	QCOMPARE(result, expected);
}

void TestKexServer::apiUrl()
{
	const QUrl url = KexMasterClient::apiUrl();

	QCOMPARE(url.scheme(), QString("https"));
	QCOMPARE(url.host(), QString("classicdoomonline.fyi"));
	QCOMPARE(url.path(), QString("/api/v2/servers"));
	QCOMPARE(QUrlQuery(url).queryItemValue("source"), QString("nightdive"));
}

void TestKexServer::qosConfiguration()
{
	const QByteArray payload =
		"{\"code\":200,\"status\":\"OK\",\"data\":{\"QosServers\":["
		"{\"ServerUrl\":\"mpsqosprod.westus.cloudapp.azure.com\",\"Region\":\"WestUs\"},"
		"{\"ServerUrl\":\"mpsqosprod.eastus.cloudapp.azure.com\",\"Region\":\"EastUs\"},"
		"{\"ServerUrl\":\"mpsqosprod.westeurope.cloudapp.azure.com\",\"Region\":\"WestEurope\"}"
		"],\"PageSize\":17}}";
	QHash<QString, QString> regionToUrl;
	QString error;

	QVERIFY(KexQosPinger::parseQosServersResponse(payload, &regionToUrl, &error));
	QCOMPARE(regionToUrl.size(), 3);
	QCOMPARE(regionToUrl.value("eastus"),
		QString("mpsqosprod.eastus.cloudapp.azure.com"));
	QCOMPARE(regionToUrl.value("westeurope"),
		QString("mpsqosprod.westeurope.cloudapp.azure.com"));
	QCOMPARE(KexQosPinger::medianPing(QList<quint32>{30, 10, 20}), 20u);
	QCOMPARE(KexQosPinger::medianPing(QList<quint32>{10, 20}), 15u);
	QCOMPARE(KexQosPinger::medianPing(QList<quint32>()), 0u);

	const QUrl url = KexQosPinger::qosServersUrl();
	QCOMPARE(url.scheme(), QString("https"));
	QCOMPARE(url.host(), QString("a0c71.playfabapi.com"));
	QCOMPARE(url.path(), QString("/MultiplayerServer/ListPartyQosServers"));

	QVERIFY(!KexQosPinger::parseQosServersResponse(QByteArray("{}"), &regionToUrl, &error));
	QVERIFY(!error.isEmpty());
}

void TestKexServer::launchConfiguration()
{
	const QList<ServerPtr> servers = parseSample();
	QVERIFY(servers.size() == 2);
	auto *server = static_cast<KexServer *>(servers[0].data());
	const QString uuidWad = QStringLiteral("212c8110-1190-425b-8bf2-37cb1666164a.wad");
	QCOMPARE(server->mods(), QStringList{uuidWad});
	QVERIFY(KexServer::isUuidWadName(uuidWad));
	QVERIFY(KexServer::isUuidWadName(QStringLiteral("ef6cccea-75ee-4707-bc55-fd1b3801efb0.WAD")));
	QVERIFY(!KexServer::isUuidWadName(QStringLiteral("doom2.wad")));
	QVERIFY(!KexServer::isUuidWadName(QStringLiteral("id24res.wad")));
	QVERIFY(KexServer::isKnownBaseIwad(QStringLiteral("doom2.wad")));
	QVERIFY(!KexServer::isKnownBaseIwad(QStringLiteral("doom2f.wad")));
	QVERIFY(!KexServer::isKnownBaseIwad(QStringLiteral("freedoom1.wad")));
	QVERIFY(!KexServer::isKnownBaseIwad(QStringLiteral("freedoom2.wad")));

	const QString script = QString::fromUtf8(KexGameClientRunner::damoConfigJson(*server));

	const QString expectedScript = QStringLiteral(
		"window.DAMO_CONFIG = {\n"
		"  roomcode: \"HKRY\",\n"
		"  connectionstring: \"\",\n"
		"  mods: [\"212c8110-1190-425b-8bf2-37cb1666164a.wad\"]\n"
		"};\n");
	QCOMPARE(script, expectedScript);

	auto *second = static_cast<KexServer *>(servers[1].data());
	const QString secondScript = QString::fromUtf8(KexGameClientRunner::damoConfigJson(*second));
	QVERIFY(secondScript.contains(QStringLiteral("  mods: []\n")));

	const QString tempDir = QDir::tempPath();
	const QString executablePath = QDir(tempDir).filePath(
		QStringLiteral("doom-rerelease-test/rerelease/DOOM.exe"));
	QCOMPARE(KexGameClientRunner::damoConfigPathForExecutable(executablePath),
		QDir(tempDir).filePath(
			QStringLiteral("doom-rerelease-test/rerelease/menu/damo_config.js")));
	const QString gameDir = QDir(tempDir).filePath(
		QStringLiteral("doom-rerelease-test/rerelease"));
	QCOMPARE(KexGameClientRunner::damoConfigPathForGameDirectory(gameDir),
		QDir(tempDir).filePath(
			QStringLiteral("doom-rerelease-test/rerelease/menu/damo_config.js")));

	QFile resource(QStringLiteral(":/kex/menu/index.html"));
	QVERIFY(resource.open(QIODevice::ReadOnly));
	QVERIFY(resource.readAll().contains("window.DAMO_CONFIG"));
}

QTEST_GUILESS_MAIN(TestKexServer)
#include "tst_kexserver.moc"
