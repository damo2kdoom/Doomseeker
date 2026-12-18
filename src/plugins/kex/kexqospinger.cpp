//------------------------------------------------------------------------------
// kexqospinger.cpp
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
#include "kexqospinger.h"

#include "kexserver.h"
#include "log.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUdpSocket>
#include <QVariant>

#include <algorithm>

namespace
{
const int PROBE_COUNT = 3;
const int PROBE_TIMEOUT_MS = 500;
const quint16 QOS_PORT = 3075;
const int PROBE_PAYLOAD_SIZE = 22;
const char PLAYFAB_SDK[] = "XPlatCppSdk-3.60.211025";
const char QOS_SERVERS_URL[] =
	"https://A0C71.playfabapi.com:443/MultiplayerServer/ListPartyQosServers?sdk=";
}

struct KexQosPinger::ProbeState
{
	QString regionKey;
	QHostAddress address;
	QUdpSocket *socket;
	QTimer *timer;
	QElapsedTimer elapsed;
	QByteArray payload;
	int sent;
	QList<quint32> samples;

	ProbeState()
		: socket(nullptr), timer(nullptr), sent(0)
	{
	}
};

KexQosPinger::KexQosPinger(QObject *parent)
	: QObject(parent),
	network(nullptr),
	qosReply(nullptr),
	qosRequestInFlight(false)
{
}

KexQosPinger::~KexQosPinger()
{
	if (qosReply != nullptr)
	{
		qosReply->disconnect(this);
		qosReply->abort();
		qosReply->deleteLater();
		qosReply = nullptr;
	}
	for (ProbeState *state : probes)
	{
		if (state->socket != nullptr)
		{
			state->socket->disconnect(this);
			delete state->socket;
		}
		if (state->timer != nullptr)
		{
			state->timer->disconnect(this);
			delete state->timer;
		}
		delete state;
	}
	probes.clear();
}

QUrl KexQosPinger::qosServersUrl()
{
	return QUrl(QString::fromLatin1(QOS_SERVERS_URL)
		+ QString::fromLatin1(PLAYFAB_SDK));
}

QString KexQosPinger::normalizedRegion(const QString &region)
{
	return region.trimmed().toLower();
}

bool KexQosPinger::parseQosServersResponse(const QByteArray &data,
	QHash<QString, QString> *regionToUrl, QString *errorString)
{
	if (regionToUrl == nullptr)
	{
		return false;
	}
	regionToUrl->clear();
	if (errorString != nullptr)
	{
		errorString->clear();
	}

	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isObject())
	{
		if (errorString != nullptr)
		{
			*errorString = tr("Invalid QoS server response JSON.");
		}
		return false;
	}

	const QJsonObject root = document.object();
	if (root.contains(QLatin1String("code"))
		&& root.value(QLatin1String("code")).toInt() != 200)
	{
		if (errorString != nullptr)
		{
			*errorString = tr("PlayFab QoS request returned error code %1.")
				.arg(root.value(QLatin1String("code")).toInt());
		}
		return false;
	}

	QJsonArray serversArray;
	const QJsonValue dataValue = root.value(QLatin1String("data"));
	if (dataValue.isObject())
	{
		serversArray = dataValue.toObject().value(QLatin1String("QosServers")).toArray();
	}
	if (serversArray.isEmpty())
	{
		serversArray = root.value(QLatin1String("QosServers")).toArray();
	}
	if (serversArray.isEmpty())
	{
		if (errorString != nullptr)
		{
			*errorString = tr("PlayFab QoS response has no QosServers list.");
		}
		return false;
	}

	for (const QJsonValue &value : serversArray)
	{
		if (!value.isObject())
		{
			continue;
		}
		const QJsonObject entry = value.toObject();
		const QString region = entry.value(QLatin1String("Region")).toString().trimmed();
		const QString serverUrl = entry.value(QLatin1String("ServerUrl")).toString().trimmed();
		if (!region.isEmpty() && !serverUrl.isEmpty())
		{
			regionToUrl->insert(normalizedRegion(region), serverUrl);
		}
	}
	return !regionToUrl->isEmpty();
}

quint32 KexQosPinger::medianPing(const QList<quint32> &samples)
{
	if (samples.isEmpty())
	{
		return 0;
	}
	QList<quint32> sorted = samples;
	std::sort(sorted.begin(), sorted.end());
	const int middle = sorted.size() / 2;
	if (sorted.size() % 2 == 1)
	{
		return sorted[middle];
	}
	return (sorted[middle - 1] + sorted[middle]) / 2;
}

void KexQosPinger::pingServers(const QList<ServerPtr> &servers)
{
	waitingServers.clear();
	for (const ServerPtr &server : servers)
	{
		KexServer *kexServer = qobject_cast<KexServer *>(server.data());
		if (kexServer == nullptr)
		{
			continue;
		}
		const QString regionKey = normalizedRegion(kexServer->location());
		if (regionKey.isEmpty())
		{
			continue;
		}
		waitingServers[regionKey].append(server);
		if (cachedPings.contains(regionKey))
		{
			kexServer->setQosResult(qosUrls.value(regionKey),
				qosAddresses.value(regionKey).toString(),
				cachedPings.value(regionKey));
		}
	}
	if (waitingServers.isEmpty())
	{
		return;
	}

	if (qosUrls.isEmpty())
	{
		fetchQosServers();
		return;
	}
	startPendingPings();
}

void KexQosPinger::fetchQosServers()
{
	if (qosRequestInFlight)
	{
		return;
	}
	if (network == nullptr)
	{
		network = new QNetworkAccessManager(this);
	}

	QNetworkRequest request(qosServersUrl());
	request.setRawHeader("Accept", "application/json");
	request.setRawHeader("Content-Type", "application/json; charset=utf-8");
	request.setRawHeader("X-PlayFabSDK", PLAYFAB_SDK);
	request.setRawHeader("X-ReportErrorAsSuccess", "true");

	const QByteArray body = QStringLiteral(
		"{\"CustomTags\":{\"Version\":\"0.0.0\"}}").toUtf8();
	qosRequestInFlight = true;
	qosReply = network->post(request, body);
	connect(qosReply, SIGNAL(finished()), this, SLOT(onQosServersReplyFinished()));
}

void KexQosPinger::onQosServersReplyFinished()
{
	QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
	if (reply == nullptr)
	{
		return;
	}
	if (reply != qosReply)
	{
		reply->deleteLater();
		return;
	}
	qosReply = nullptr;
	qosRequestInFlight = false;

	const QByteArray data = reply->readAll();
	const QNetworkReply::NetworkError error = reply->error();
	const QString errorText = reply->errorString();
	reply->deleteLater();

	if (error != QNetworkReply::NoError)
	{
		gLog << tr("KEX QoS: could not fetch QoS servers: %1").arg(errorText);
		return;
	}

	QHash<QString, QString> urls;
	QString parseError;
	if (!parseQosServersResponse(data, &urls, &parseError))
	{
		gLog << tr("KEX QoS: invalid QoS server response: %1").arg(parseError);
		return;
	}
	qosUrls = urls;
	startPendingPings();
}

void KexQosPinger::startPendingPings()
{
	for (auto it = waitingServers.constBegin(); it != waitingServers.constEnd(); ++it)
	{
		startRegionPing(it.key());
	}
}

void KexQosPinger::startRegionPing(const QString &regionKey)
{
	if (probes.contains(regionKey) || resolvingRegions.contains(regionKey))
	{
		return;
	}
	if (!qosUrls.contains(regionKey))
	{
		return;
	}
	if (qosAddresses.contains(regionKey))
	{
		beginProbe(regionKey, qosAddresses.value(regionKey));
		return;
	}

	const QString host = qosUrls.value(regionKey);
	const int lookupId = QHostInfo::lookupHost(host, this, SLOT(onHostResolved(QHostInfo)));
	resolvingRegions.insert(regionKey);
	lookupRegions.insert(lookupId, regionKey);
}

void KexQosPinger::onHostResolved(QHostInfo info)
{
	const QString regionKey = lookupRegions.take(info.lookupId());
	if (regionKey.isEmpty())
	{
		return;
	}
	resolvingRegions.remove(regionKey);
	if (info.error() != QHostInfo::NoError || info.addresses().isEmpty())
	{
		return;
	}

	QHostAddress address;
	for (const QHostAddress &candidate : info.addresses())
	{
		if (candidate.protocol() == QAbstractSocket::IPv4Protocol)
		{
			address = candidate;
			break;
		}
	}
	if (address.isNull())
	{
		address = info.addresses().first();
	}
	qosAddresses.insert(regionKey, address);
	if (waitingServers.contains(regionKey))
	{
		beginProbe(regionKey, address);
	}
}

void KexQosPinger::beginProbe(const QString &regionKey, const QHostAddress &address)
{
	if (probes.contains(regionKey))
	{
		return;
	}

	ProbeState *state = new ProbeState();
	state->regionKey = regionKey;
	state->address = address;
	state->socket = new QUdpSocket(this);
	state->timer = new QTimer(this);
	state->timer->setSingleShot(true);
	state->timer->setInterval(PROBE_TIMEOUT_MS);

	const QAbstractSocket::NetworkLayerProtocol protocol = address.protocol();
	const QHostAddress bindAddress = protocol == QAbstractSocket::IPv6Protocol
		? QHostAddress(QHostAddress::AnyIPv6)
		: QHostAddress(QHostAddress::AnyIPv4);
	const bool bound = state->socket->bind(bindAddress, 0);
	if (!bound)
	{
		state->socket->deleteLater();
		state->timer->deleteLater();
		delete state;
		return;
	}

	connect(state->socket, &QUdpSocket::readyRead, this,
		[this, regionKey]() { onProbeReadyRead(regionKey); });
	connect(state->timer, &QTimer::timeout, this,
		[this, regionKey]() { onProbeTimeout(regionKey); });

	probes.insert(regionKey, state);
	sendNextProbe(regionKey);
}

void KexQosPinger::sendNextProbe(const QString &regionKey)
{
	ProbeState *state = probes.value(regionKey, nullptr);
	if (state == nullptr)
	{
		return;
	}
	if (state->sent >= PROBE_COUNT)
	{
		finishProbe(regionKey);
		return;
	}

	QByteArray payload(PROBE_PAYLOAD_SIZE, '\0');
	payload[0] = static_cast<char>(0xFF);
	payload[1] = static_cast<char>(0xFF);
	const quint32 nonce = static_cast<quint32>(state->sent + 1) * 2654435761u;
	for (int i = 2; i < payload.size(); ++i)
	{
		payload[i] = static_cast<char>((nonce >> ((i % 4) * 8)) & 0xFF);
	}
	state->payload = payload;
	++state->sent;
	state->elapsed.start();
	state->timer->start();
	state->socket->writeDatagram(payload, state->address, QOS_PORT);
}

void KexQosPinger::onProbeReadyRead(const QString &regionKey)
{
	ProbeState *state = probes.value(regionKey, nullptr);
	if (state == nullptr)
	{
		return;
	}
	while (state->socket->hasPendingDatagrams())
	{
		QByteArray data;
		data.resize(static_cast<int>(state->socket->pendingDatagramSize()));
		QHostAddress sender;
		quint16 senderPort = 0;
		const qint64 bytesRead = state->socket->readDatagram(
			data.data(), data.size(), &sender, &senderPort);
		if (bytesRead < 0 || data.size() < 2)
		{
			continue;
		}
		if (senderPort != QOS_PORT)
		{
			continue;
		}
		if (static_cast<quint8>(data.at(0)) != 0
			|| static_cast<quint8>(data.at(1)) != 0)
		{
			continue;
		}
		if (data.size() != state->payload.size()
			|| data.mid(2) != state->payload.mid(2))
		{
			continue;
		}
		const quint32 rtt = static_cast<quint32>(state->elapsed.elapsed());
		state->samples.append(rtt);
		state->timer->stop();
		sendNextProbe(regionKey);
		return;
	}
}

void KexQosPinger::onProbeTimeout(const QString &regionKey)
{
	ProbeState *state = probes.value(regionKey, nullptr);
	if (state == nullptr)
	{
		return;
	}
	sendNextProbe(regionKey);
}

void KexQosPinger::finishProbe(const QString &regionKey)
{
	ProbeState *state = probes.take(regionKey);
	if (state == nullptr)
	{
		return;
	}
	if (state->socket != nullptr)
	{
		state->socket->disconnect(this);
		state->socket->close();
		state->socket->deleteLater();
	}
	if (state->timer != nullptr)
	{
		state->timer->stop();
		state->timer->disconnect(this);
		state->timer->deleteLater();
	}
	const QList<quint32> samples = state->samples;
	delete state;

	const quint32 ping = medianPing(samples);
	if (ping == 0)
	{
		return;
	}
	cachedPings.insert(regionKey, ping);
	applyPingToServers(regionKey, ping);
}

void KexQosPinger::applyPingToServers(const QString &regionKey, quint32 ping)
{
	const QList<ServerPtr> servers = waitingServers.value(regionKey);
	const QString host = qosUrls.value(regionKey);
	const QString ip = qosAddresses.value(regionKey).toString();
	for (const ServerPtr &server : servers)
	{
		KexServer *kexServer = qobject_cast<KexServer *>(server.data());
		if (kexServer == nullptr)
		{
			continue;
		}
		if (normalizedRegion(kexServer->location()) == regionKey)
		{
			kexServer->setQosResult(host, ip, ping);
		}
	}
}
