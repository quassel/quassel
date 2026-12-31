/***************************************************************************
 *   Copyright (C) 2005-2026 by the Quassel Project                        *
 *   devel@quassel-irc.org                                                 *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) version 3.                                           *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.         *
 ***************************************************************************/

#include "testglobal.h"

#include <functional>
#include <memory>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>

#include "client.h"
#include "clientidentity.h"
#include "core.h"
#include "coreconnection.h"
#include "integrationtestsupport.h"
#include "network.h"

namespace {

bool waitUntil(const std::function<bool()>& predicate, int timeoutMs = 5000)
{
    QElapsedTimer timer;
    timer.start();
    while (!predicate() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 25);
    }
    return predicate();
}

}  // namespace

class CoreNetworkTest : public ::testing::Test
{
protected:
    static void SetUpTestSuite()
    {
        test::QuasselTestSupport::ensureInitialized(Quassel::Monolithic);

        _client = std::make_unique<Client>(test::QuasselTestSupport::createTestUi());
        _core = std::make_unique<Core>();
        _core->init();
        _bridge = std::make_unique<test::InternalCoreConnectionBridge>(_core.get());

        QSignalSpy connectedSpy(_client.get(), &Client::connected);
        ASSERT_TRUE(Client::coreConnection()->connectToCore());
        if (!Client::isConnected()) {
            ASSERT_TRUE(connectedSpy.wait(5000));
        }

        if (Client::identityIds().isEmpty()) {
            QSignalSpy identitySpy(_client.get(), &Client::identityCreated);
            CertIdentity identity(IdentityId{});
            identity.setToDefaults();
            Client::createIdentity(identity);
            ASSERT_TRUE(waitUntil([&]() { return !Client::identityIds().isEmpty() || !identitySpy.isEmpty(); }));
        }
        ASSERT_FALSE(Client::identityIds().isEmpty());
        _identityId = Client::identityIds().first();
    }

    static void TearDownTestSuite()
    {
        _bridge.reset();
        _client.reset();
        _core.reset();
    }

    const Network* createSslNetwork(const QString& name,
                                    quint16 port,
                                    quint16 autoReconnectRetries,
                                    bool unlimitedReconnectRetries)
    {
        Network::Server server;
        server.host = QStringLiteral("127.0.0.1");
        server.port = port;
        server.useSsl = true;
        server.sslVerify = false;

        NetworkInfo networkInfo;
        networkInfo.networkName = name;
        networkInfo.identity = _identityId;
        networkInfo.serverList = {server};
        networkInfo.useAutoReconnect = true;
        networkInfo.autoReconnectInterval = 60;
        networkInfo.autoReconnectRetries = autoReconnectRetries;
        networkInfo.unlimitedReconnectRetries = unlimitedReconnectRetries;
        networkInfo.codecForServer.clear();
        networkInfo.codecForEncoding.clear();
        networkInfo.codecForDecoding.clear();

        QSignalSpy networkCreatedSpy(_client.get(), &Client::networkCreated);
        Client::createNetwork(networkInfo);
        if (!waitUntil([&]() { return !networkCreatedSpy.isEmpty(); })) {
            return nullptr;
        }

        const NetworkId networkId = networkCreatedSpy.first().first().value<NetworkId>();
        return Client::network(networkId);
    }

    static std::unique_ptr<Client> _client;
    static std::unique_ptr<Core> _core;
    static std::unique_ptr<test::InternalCoreConnectionBridge> _bridge;
    static IdentityId _identityId;
};

std::unique_ptr<Client> CoreNetworkTest::_client;
std::unique_ptr<Core> CoreNetworkTest::_core;
std::unique_ptr<test::InternalCoreConnectionBridge> CoreNetworkTest::_bridge;
IdentityId CoreNetworkTest::_identityId;

TEST_F(CoreNetworkTest, sslHandshakeFailureAutoReconnectsWithoutCrashing)
{
    QTcpServer plainTextServer;
    ASSERT_TRUE(plainTextServer.listen(QHostAddress::LocalHost, 0));

    int incomingConnections = 0;
    QObject::connect(&plainTextServer, &QTcpServer::newConnection, &plainTextServer, [&plainTextServer, &incomingConnections]() {
        while (QTcpSocket* client = plainTextServer.nextPendingConnection()) {
            ++incomingConnections;
            // Send plain-text IRC data so QSslSocket fails the TLS handshake (wrong version number)
            client->write(":irc.example.invalid NOTICE * :*** Plain-text server\r\n");
            client->flush();
            QObject::connect(client, &QAbstractSocket::disconnected, client, &QObject::deleteLater);
        }
    });

    const Network* network = createSslNetwork(QStringLiteral("SslFailNet"), plainTextServer.serverPort(), 3, false);
    ASSERT_NE(nullptr, network);

    int reconnectingTransitions = 0;
    QObject::connect(network, &Network::connectionStateSet, network, [&reconnectingTransitions](Network::ConnectionState state) {
        if (state == Network::Reconnecting) {
            ++reconnectingTransitions;
        }
    });

    network->requestConnect();

    // Expect both the initial attempt and the immediate queued first retry to fail cleanly
    ASSERT_TRUE(waitUntil([&]() { return incomingConnections >= 2 && reconnectingTransitions >= 2; }));

    EXPECT_EQ(incomingConnections, 2);
    EXPECT_EQ(network->connectionState(), Network::Reconnecting);

    network->requestDisconnect();
    ASSERT_TRUE(waitUntil([&]() { return network->connectionState() == Network::Disconnected; }));
}

TEST_F(CoreNetworkTest, sslHandshakeFailureWithUnlimitedRetriesDelaysSubsequentAttempts)
{
    QTcpServer plainTextServer;
    ASSERT_TRUE(plainTextServer.listen(QHostAddress::LocalHost, 0));

    int incomingConnections = 0;
    QObject::connect(&plainTextServer, &QTcpServer::newConnection, &plainTextServer, [&plainTextServer, &incomingConnections]() {
        while (QTcpSocket* client = plainTextServer.nextPendingConnection()) {
            ++incomingConnections;
            client->write(":irc.example.invalid NOTICE * :*** Plain-text server\r\n");
            client->flush();
            QObject::connect(client, &QAbstractSocket::disconnected, client, &QObject::deleteLater);
        }
    });

    const Network* network = createSslNetwork(QStringLiteral("SslFailUnlimitedNet"), plainTextServer.serverPort(), 0, true);
    ASSERT_NE(nullptr, network);

    int reconnectingTransitions = 0;
    QObject::connect(network, &Network::connectionStateSet, network, [&reconnectingTransitions](Network::ConnectionState state) {
        if (state == Network::Reconnecting) {
            ++reconnectingTransitions;
        }
    });

    network->requestConnect();

    ASSERT_TRUE(waitUntil([&]() { return incomingConnections >= 2 && reconnectingTransitions >= 2; }));

    // Ensure the 0ms immediate retry does not leak into subsequent retries (must wait autoReconnectInterval)
    QElapsedTimer delayCheck;
    delayCheck.start();
    while (delayCheck.elapsed() < 200) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 25);
    }

    EXPECT_EQ(incomingConnections, 2);
    EXPECT_EQ(network->connectionState(), Network::Reconnecting);

    network->requestDisconnect();
    ASSERT_TRUE(waitUntil([&]() { return network->connectionState() == Network::Disconnected; }));
}
