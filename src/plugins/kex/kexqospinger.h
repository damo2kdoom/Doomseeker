//------------------------------------------------------------------------------
// kexqospinger.h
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
#ifndef DOOMSEEKER_PLUGINS_KEX_KEXQOSPINGER_H
#define DOOMSEEKER_PLUGINS_KEX_KEXQOSPINGER_H

#include "serverapi/serverptr.h"
#include <QHash>
#include <QHostAddress>
#include <QHostInfo>
#include <QList>
#include <QObject>
#include <QSet>
#include <QString>
#include <QUrl>

class KexServer;
class QNetworkAccessManager;
class QNetworkReply;
class QTimer;
class QUdpSocket;

class KexQosPinger : public QObject
{
	Q_OBJECT

public:
	explicit KexQosPinger(QObject *parent = nullptr);
	~KexQosPinger() override;

	void pingServers(const QList<ServerPtr> &servers);

	static QUrl qosServersUrl();

	// Parses a ListPartyQosServers response into region URLs.
	static bool parseQosServersResponse(const QByteArray &data,
		QHash<QString, QString> *regionToUrl, QString *errorString = nullptr);

	static quint32 medianPing(const QList<quint32> &samples);

private slots:
	void onQosServersReplyFinished();
	void onHostResolved(QHostInfo info);

private:
	struct ProbeState;

	QNetworkAccessManager *network;
	QNetworkReply *qosReply;
	bool qosRequestInFlight;

	QHash<QString, QString> qosUrls;
	QHash<QString, QHostAddress> qosAddresses;
	QHash<int, QString> lookupRegions;
	QSet<QString> resolvingRegions;
	QHash<QString, quint32> cachedPings;
	QHash<QString, QList<ServerPtr>> waitingServers;
	QHash<QString, ProbeState *> probes;

	static QString normalizedRegion(const QString &region);

	void fetchQosServers();
	void startPendingPings();
	void startRegionPing(const QString &regionKey);
	void beginProbe(const QString &regionKey, const QHostAddress &address);
	void sendNextProbe(const QString &regionKey);
	void onProbeReadyRead(const QString &regionKey);
	void onProbeTimeout(const QString &regionKey);
	void finishProbe(const QString &regionKey);
	void applyPingToServers(const QString &regionKey, quint32 ping);
};

#endif
