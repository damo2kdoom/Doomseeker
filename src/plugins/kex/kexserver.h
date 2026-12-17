//------------------------------------------------------------------------------
// kexserver.h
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
#ifndef DOOMSEEKER_PLUGINS_KEX_KEXSERVER_H
#define DOOMSEEKER_PLUGINS_KEX_KEXSERVER_H

#include "serverapi/server.h"

class QJsonObject;

class KexServer : public Server
{
	Q_OBJECT

public:
	explicit KexServer(const QHostAddress &address, unsigned short port);

	// Extracts the server identity and room code.
	static bool apiIdentity(const QJsonObject &entry, QString *id,
		QString *roomCode = nullptr);

	// Derives an RFC 5737 endpoint from the identity.
	static void syntheticEndpoint(const QString &identity, QHostAddress *address,
		unsigned short *port);

	static GameMode gameModeForApiName(const QString &modeName);
	static bool isKnownBaseIwad(const QString &wadName);
	static bool isUuidWadName(const QString &wadName);

	// Applies a classicdoomonline.fyi entry. Returns false for
	// non-nightdive entries or entries without an identity.
	bool applyApiEntry(const QJsonObject &entry);

	// Marks API data fresh without queueing UDP probes.
	void refreshApiData();

	void setQosPing(unsigned int ping);
	void setQosResult(const QString &host, const QString &ip, unsigned int ping);
	unsigned int qosPing() const { return m_qosPing; }
	const QString &qosHost() const { return m_qosHost; }
	const QString &qosIp() const { return m_qosIp; }

	const QString &apiId() const { return m_apiId; }
	const QString &roomCode() const { return m_roomCode; }
	const QString &gameTitle() const { return m_gameTitle; }
	const QString &region() const { return m_region; }
	const QString &location() const { return m_location; }
	const QString &statusText() const { return m_statusText; }
	const QStringList &mods() const { return m_mods; }

	EnginePlugin *plugin() const override;
	GameClientRunner *gameRunner() override;
	TooltipGenerator *tooltipGenerator() const override;

	QString customDetails();

protected:
	QByteArray createSendRequest();
	Response readRequest(const QByteArray &data);

private:
	QString m_apiId;
	QString m_roomCode;
	QString m_gameTitle;
	QString m_region;
	QString m_location;
	QString m_statusText;
	QStringList m_mods;
	unsigned int m_qosPing;
	QString m_qosHost;
	QString m_qosIp;
};

#endif
