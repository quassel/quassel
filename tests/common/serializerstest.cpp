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

#include <QByteArray>
#include <QDataStream>
#include <QDateTime>
#include <QMetaType>
#include <QTimeZone>
#include <QVariantList>

#include "bufferinfo.h"
#include "identity.h"
#include "integrationtestsupport.h"
#include "message.h"
#include "mockedpeer.h"
#include "network.h"
#include "peer.h"
#include "quassel.h"
#include "serializers/serializers.h"
#include "signalproxy.h"
#include "testglobal.h"

class SerializersTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        test::QuasselTestSupport::ensureInitialized(Quassel::Monolithic);
    }
};

TEST_F(SerializersTest, utcDateTimeWireFormatAndRoundTrip)
{
    const Quassel::Features features;
    const QList<qint64> timestamps{0LL, 1714567890123LL};

    for (qint64 msecs : timestamps) {
        const QDateTime original = QDateTime::fromMSecsSinceEpoch(msecs, QTimeZone::UTC);

        QByteArray data;
        {
            QDataStream out(&data, QIODevice::WriteOnly);
            out.setVersion(QDataStream::Qt_4_2);
            out << original;
            ASSERT_EQ(out.status(), QDataStream::Ok);
        }

        // Qt_4_2 QDateTime format: 4-byte Julian day + 4-byte msecs + 1-byte timeSpec (UTC == 2)
        ASSERT_EQ(data.size(), 9);
        EXPECT_EQ(static_cast<quint8>(data.at(8)), static_cast<quint8>(2));

        QDateTime decoded;
        QDataStream in(data);
        in.setVersion(QDataStream::Qt_4_2);
        ASSERT_TRUE(Serializers::deserialize(in, features, decoded));
        EXPECT_TRUE(in.atEnd());
        EXPECT_EQ(decoded.timeSpec(), Qt::UTC);
        EXPECT_EQ(decoded.toMSecsSinceEpoch(), msecs);
    }
}

TEST_F(SerializersTest, messageAndCoreTypesRoundTrip)
{
    SignalProxy proxy(SignalProxy::ProxyMode::Server, nullptr);
    test::MockedPeer peer;
    const Quassel::Features features;
    peer.setFeatures(features);
    proxy.setTargetPeer(&peer);
    proxy.setSourcePeer(&peer);

    const BufferInfo bufferInfo(BufferId(42), NetworkId(7), BufferInfo::ChannelBuffer, 3, QStringLiteral("#quassel"));
    const QDateTime timestamp = QDateTime::fromMSecsSinceEpoch(1714567890123LL, QTimeZone::UTC);

    Message message(timestamp,
                    bufferInfo,
                    Message::Plain,
                    QStringLiteral("Hello Qt 6"),
                    QStringLiteral("alice!user@host"),
                    QStringLiteral("@+"),
                    QStringLiteral("Alice Example"),
                    QStringLiteral("https://example.invalid/avatar.png"),
                    Message::Highlight);
    message.setMsgId(MsgId(1LL << 40));

    Identity identity(IdentityId(9));
    identity.setIdentityName(QStringLiteral("Default"));
    identity.setRealName(QStringLiteral("Quassel User"));
    identity.setNicks({QStringLiteral("quassel"), QStringLiteral("quassel_")});

    NetworkInfo networkInfo;
    networkInfo.networkId = NetworkId(7);
    networkInfo.networkName = QStringLiteral("Libera.Chat");
    networkInfo.identity = IdentityId(9);
    Network::Server server(QStringLiteral("irc.libera.chat"), 6697, QStringLiteral("secret"), true, true);
    networkInfo.serverList = {server};

    const QVariantList input{
        QVariant::fromValue(message),
        QVariant::fromValue(bufferInfo),
        QVariant::fromValue(identity),
        QVariant::fromValue(networkInfo),
        QVariant::fromValue(BufferId(42)),
        QVariant::fromValue(NetworkId(7)),
        QVariant::fromValue(IdentityId(9)),
        QVariant::fromValue(MsgId(1LL << 40)),
    };

    QByteArray wire;
    {
        QDataStream out(&wire, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_4_2);
        out << input;
        ASSERT_EQ(out.status(), QDataStream::Ok);
    }

    QVariantList output;
    QDataStream in(wire);
    in.setVersion(QDataStream::Qt_4_2);
    ASSERT_TRUE(Serializers::deserialize(in, features, output));
    EXPECT_TRUE(in.atEnd());
    ASSERT_EQ(output.size(), input.size());

    const auto decodedMsg = output[0].value<Message>();
    EXPECT_EQ(decodedMsg.msgId(), message.msgId());
    EXPECT_EQ(decodedMsg.timestamp().toMSecsSinceEpoch(), timestamp.toMSecsSinceEpoch());
    EXPECT_EQ(decodedMsg.bufferInfo().bufferId(), bufferInfo.bufferId());
    EXPECT_EQ(decodedMsg.bufferInfo().networkId(), bufferInfo.networkId());
    EXPECT_EQ(decodedMsg.bufferInfo().bufferName(), bufferInfo.bufferName());
    EXPECT_EQ(decodedMsg.type(), message.type());
    EXPECT_EQ(decodedMsg.flags(), message.flags());
    EXPECT_EQ(decodedMsg.sender(), message.sender());
    EXPECT_EQ(decodedMsg.senderPrefixes(), message.senderPrefixes());
    EXPECT_EQ(decodedMsg.realName(), message.realName());
    EXPECT_EQ(decodedMsg.avatarUrl(), message.avatarUrl());
    EXPECT_EQ(decodedMsg.contents(), message.contents());

    const auto decodedBuffer = output[1].value<BufferInfo>();
    EXPECT_EQ(decodedBuffer.bufferId(), bufferInfo.bufferId());
    EXPECT_EQ(decodedBuffer.networkId(), bufferInfo.networkId());
    EXPECT_EQ(decodedBuffer.type(), bufferInfo.type());
    EXPECT_EQ(decodedBuffer.groupId(), bufferInfo.groupId());
    EXPECT_EQ(decodedBuffer.bufferName(), bufferInfo.bufferName());

    const auto decodedIdentity = output[2].value<Identity>();
    EXPECT_EQ(decodedIdentity, identity);

    const auto decodedNet = output[3].value<NetworkInfo>();
    EXPECT_EQ(decodedNet.networkId, networkInfo.networkId);
    EXPECT_EQ(decodedNet.networkName, networkInfo.networkName);
    EXPECT_EQ(decodedNet.identity, networkInfo.identity);
    ASSERT_EQ(decodedNet.serverList.size(), 1);
    EXPECT_EQ(decodedNet.serverList[0].host, server.host);
    EXPECT_EQ(decodedNet.serverList[0].port, server.port);
    EXPECT_EQ(decodedNet.serverList[0].password, server.password);
    EXPECT_EQ(decodedNet.serverList[0].useSsl, server.useSsl);
    EXPECT_EQ(decodedNet.serverList[0].sslVerify, server.sslVerify);

    EXPECT_EQ(output[4].value<BufferId>(), BufferId(42));
    EXPECT_EQ(output[5].value<NetworkId>(), NetworkId(7));
    EXPECT_EQ(output[6].value<IdentityId>(), IdentityId(9));
    EXPECT_EQ(output[7].value<MsgId>(), MsgId(1LL << 40));

    proxy.setTargetPeer(nullptr);
    proxy.setSourcePeer(nullptr);
}

TEST_F(SerializersTest, peerPtrMetaTypeRoundTrip)
{
    const QMetaType metaType = QMetaType::fromType<PeerPtr>();
    ASSERT_TRUE(metaType.hasRegisteredDataStreamOperators());
    EXPECT_STREQ(metaType.name(), "PeerPtr");
    EXPECT_EQ(QMetaType::fromName("PeerPtr"), metaType);

    test::MockedPeer peer;
    const QVariantList input{QVariant::fromValue<PeerPtr>(&peer)};

    QByteArray wire;
    {
        QDataStream out(&wire, QIODevice::WriteOnly);
        out.setVersion(QDataStream::Qt_4_2);
        out << input;
        ASSERT_EQ(out.status(), QDataStream::Ok);
    }

    EXPECT_TRUE(wire.contains(QByteArrayLiteral("PeerPtr\0")));

    QVariantList output;
    QDataStream in(wire);
    in.setVersion(QDataStream::Qt_4_2);
    ASSERT_TRUE(Serializers::deserialize(in, Quassel::Features{}, output));
    EXPECT_TRUE(in.atEnd());
    ASSERT_EQ(output.size(), 1);
    EXPECT_EQ(output[0].value<PeerPtr>(), nullptr);
}

TEST_F(SerializersTest, featuresLegacyRoundTrip)
{
    const Quassel::Features allFeatures;
    const Quassel::LegacyFeatures legacyBits = allFeatures.toLegacyFeatures();
    ASSERT_NE(legacyBits, Quassel::LegacyFeatures{});

    const Quassel::Features legacyOnly(QStringList{}, legacyBits);
    EXPECT_TRUE(legacyOnly.isEnabled(Quassel::Feature::SynchronizedMarkerLine));
    EXPECT_TRUE(legacyOnly.isEnabled(Quassel::Feature::SaslAuthentication));
    EXPECT_TRUE(legacyOnly.isEnabled(Quassel::Feature::ExtendedFeatures));
    EXPECT_FALSE(legacyOnly.isEnabled(Quassel::Feature::LongTime));
    EXPECT_FALSE(legacyOnly.isEnabled(Quassel::Feature::LongMessageId));
    EXPECT_FALSE(legacyOnly.isEnabled(Quassel::Feature::RichMessages));
}
