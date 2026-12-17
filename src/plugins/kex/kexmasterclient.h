//------------------------------------------------------------------------------
// kexmasterclient.h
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
#ifndef DOOMSEEKER_PLUGINS_KEX_KEXMASTERCLIENT_H
#define DOOMSEEKER_PLUGINS_KEX_KEXMASTERCLIENT_H

#include "serverapi/masterclient.h"
#include <QList>
#include <QUrl>

class KexQosPinger;
class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

class KexMasterClient : public MasterClient
{
	Q_OBJECT

public:
	KexMasterClient();
	~KexMasterClient() override;

	const EnginePlugin *plugin() const override;

	static QUrl apiUrl();

	// Parses a classicdoomonline.fyi server list response.
	static bool parseServerListResponse(const QByteArray &data,
		QList<ServerPtr> *servers, QString *errorString = nullptr);

public slots:
	void refreshStarts() override;

protected:
	QByteArray createServerListRequest() override;
	Response readMasterResponse(const QByteArray &data) override;
	void timeoutRefreshEx() override;

private slots:
	void onReplyFinished();
	void refreshServerData();

private:
	QNetworkAccessManager *network;
	QNetworkReply *reply;
	QTimer *keepaliveTimer;
	KexQosPinger *qosPinger;

	void abortPendingRequest();
};

#endif
