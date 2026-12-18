//------------------------------------------------------------------------------
// kexmasterclient.cpp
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
#include "kexmasterclient.h"

#include "kexengineplugin.h"
#include "kexqospinger.h"
#include "kexserver.h"
#include "log.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QVariant>

namespace
{
// Below EP_RefreshThreshold (255 seconds).
const int KEX_SERVER_KEEPALIVE_MS = 30000;
const char API_URL[] =
	"https://classicdoomonline.fyi/api/v2/servers?source=nightdive";
}

KexMasterClient::KexMasterClient()
	: MasterClient(),
	network(nullptr),
	reply(nullptr),
	keepaliveTimer(nullptr),
	qosPinger(new KexQosPinger(this))
{
}

KexMasterClient::~KexMasterClient()
{
	abortPendingRequest();
	if (network != nullptr)
	{
		network->disconnect();
		delete network;
		network = nullptr;
	}
}

QUrl KexMasterClient::apiUrl()
{
	return QUrl(QString::fromLatin1(API_URL));
}

const EnginePlugin *KexMasterClient::plugin() const
{
	return KexEnginePlugin::staticInstance();
}

bool KexMasterClient::parseServerListResponse(const QByteArray &data,
	QList<ServerPtr> *servers, QString *errorString)
{
	if (servers == nullptr)
	{
		return false;
	}
	servers->clear();
	if (errorString != nullptr)
	{
		errorString->clear();
	}

	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
	if (parseError.error != QJsonParseError::NoError)
	{
		if (errorString != nullptr)
		{
			*errorString = QString("JSON parse error at offset %1: %2")
				.arg(parseError.offset).arg(parseError.errorString());
		}
		return false;
	}
	if (!document.isObject())
	{
		if (errorString != nullptr)
		{
			*errorString = QStringLiteral("Response root is not a JSON object.");
		}
		return false;
	}

	const QJsonValue serversValue = document.object().value(QLatin1String("servers"));
	if (!serversValue.isArray())
	{
		if (errorString != nullptr)
		{
			*errorString = QStringLiteral("Response is missing the \"servers\" array.");
		}
		return false;
	}

	for (const QJsonValue &value : serversValue.toArray())
	{
		if (!value.isObject())
		{
			continue;
		}
		const QJsonObject entry = value.toObject();

		QString identity;
		if (!KexServer::apiIdentity(entry, &identity))
		{
			continue;
		}

		QHostAddress address;
		unsigned short port = 0;
		KexServer::syntheticEndpoint(identity, &address, &port);
		QSharedPointer<KexServer> server(new KexServer(address, port));
		if (!server->applyApiEntry(entry))
		{
			continue;
		}

		ServerPtr baseServer = server;
		baseServer->setSelf(baseServer.toWeakRef());
		server->refreshApiData();
		servers->append(baseServer);
	}
	return true;
}

QByteArray KexMasterClient::createServerListRequest()
{
	return QByteArray();
}

MasterClient::Response KexMasterClient::readMasterResponse(const QByteArray &data)
{
	QList<ServerPtr> parsed;
	QString parseError;
	if (!parseServerListResponse(data, &parsed, &parseError))
	{
		return RESPONSE_BAD;
	}

	emptyServerList();
	for (const ServerPtr &server : parsed)
	{
		registerNewServer(server);
	}
	emit listUpdated();
	if (qosPinger != nullptr)
	{
		qosPinger->pingServers(parsed);
	}
	return RESPONSE_GOOD;
}

void KexMasterClient::refreshStarts()
{
	MasterClient::refreshStarts();
	abortPendingRequest();

	if (network == nullptr)
	{
		network = new QNetworkAccessManager(this);
	}

	QNetworkRequest request(apiUrl());
	request.setRawHeader("Accept", "application/json");
	request.setRawHeader("User-Agent", "Doomseeker-KEX");
	reply = network->get(request);
	connect(reply, SIGNAL(finished()), this, SLOT(onReplyFinished()));

	if (keepaliveTimer == nullptr)
	{
		keepaliveTimer = new QTimer(this);
		keepaliveTimer->setInterval(KEX_SERVER_KEEPALIVE_MS);
		connect(keepaliveTimer, SIGNAL(timeout()),
			this, SLOT(refreshServerData()));
	}
	keepaliveTimer->start();
}

void KexMasterClient::timeoutRefreshEx()
{
	abortPendingRequest();
}

void KexMasterClient::abortPendingRequest()
{
	if (reply != nullptr)
	{
		reply->disconnect(this);
		reply->abort();
		reply->deleteLater();
		reply = nullptr;
	}
}

void KexMasterClient::refreshServerData()
{
	if (!isEnabled())
	{
		return;
	}
	for (int i = 0; i < numServers(); ++i)
	{
		ServerPtr server = (*this)[i];
		if (server.isNull())
		{
			continue;
		}
		KexServer *kexServer = qobject_cast<KexServer *>(server.data());
		if (kexServer != nullptr)
		{
			kexServer->refreshApiData();
		}
		else
		{
			server->refreshStops(Server::RESPONSE_GOOD);
		}
	}
}

void KexMasterClient::onReplyFinished()
{
	QNetworkReply *finished = qobject_cast<QNetworkReply *>(sender());
	if (finished == nullptr)
	{
		return;
	}
	if (finished != reply)
	{
		finished->deleteLater();
		return;
	}
	reply = nullptr;

	const QByteArray data = finished->readAll();
	const QVariant statusAttribute =
		finished->attribute(QNetworkRequest::HttpStatusCodeAttribute);
	const int httpStatus = statusAttribute.isValid() ? statusAttribute.toInt() : 0;
	const QNetworkReply::NetworkError networkError = finished->error();
	const QString errorString = finished->errorString();
	finished->deleteLater();

	if (networkError != QNetworkReply::NoError
		|| (httpStatus != 0 && (httpStatus < 200 || httpStatus >= 300)))
	{
		QString errorMessage;
		if (httpStatus != 0)
		{
			errorMessage = tr("Could not fetch the server list (HTTP %1): %2")
				.arg(httpStatus).arg(errorString);
		}
		else
		{
			errorMessage = tr("Could not fetch the server list: %1").arg(errorString);
		}
		gLog << QString("KEX master server error: %1").arg(errorMessage);
		emit message(engineName(), errorMessage, true);
		emit listUpdated();
		return;
	}

	QList<ServerPtr> parsed;
	QString parseError;
	if (!parseServerListResponse(data, &parsed, &parseError))
	{
		const QString errorMessage =
			tr("Invalid server list response from %1: %2")
				.arg(apiUrl().host(), parseError);
		gLog << QString("KEX master server error: %1").arg(errorMessage);
		emit message(engineName(), errorMessage, true);
		emit listUpdated();
		return;
	}

	for (const ServerPtr &server : parsed)
	{
		registerNewServer(server);
	}
	emit listUpdated();
	if (qosPinger != nullptr)
	{
		qosPinger->pingServers(parsed);
	}
}
