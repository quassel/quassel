/***************************************************************************
 *   Copyright (C) 2005-2027 by the Quassel Project                        *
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
#include <QIODevice>
#include <QMetaType>
#include <QTimeZone>
#include <QVariantList>
#include <QVariantMap>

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

namespace {

enum class NestingKind
{
    QVariant,
    QVariantList,
    QVariantMap,
};

QByteArray buildNestedVariant(NestingKind kind, int depth)
{
    QByteArray wire;
    QDataStream out(&wire, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_4_2);

    for (int i = 0; i < depth - 1; ++i) {
        switch (kind) {
        case NestingKind::QVariant:
            out << static_cast<quint32>(Serializers::Types::VariantType::QVariant) << static_cast<qint8>(0);
            break;
        case NestingKind::QVariantList:
            out << static_cast<quint32>(Serializers::Types::VariantType::QVariantList) << static_cast<qint8>(0)
                << static_cast<quint32>(1);
            break;
        case NestingKind::QVariantMap:
            out << static_cast<quint32>(Serializers::Types::VariantType::QVariantMap) << static_cast<qint8>(0)
                << static_cast<quint32>(1) << QStringLiteral("k");
            break;
        }
    }

    out << static_cast<quint32>(Serializers::Types::VariantType::Int) << static_cast<qint8>(0) << static_cast<qint32>(42);
    return wire;
}

QByteArray wrapInTopLevelList(const QByteArray& elementWire)
{
    QByteArray wire;
    QDataStream out(&wire, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_4_2);
    out << static_cast<quint32>(1);
    out.writeRawData(elementWire.constData(), elementWire.size());
    return wire;
}

QVariant unwrapNestedVariant(const QVariant& value, NestingKind kind, int depth)
{
    QVariant current = value;
    for (int i = 0; i < depth - 1; ++i) {
        switch (kind) {
        case NestingKind::QVariant:
            return current;
        case NestingKind::QVariantList: {
            const QVariantList list = current.toList();
            if (list.size() != 1)
                return {};
            current = list.first();
            break;
        }
        case NestingKind::QVariantMap: {
            const QVariantMap map = current.toMap();
            if (map.size() != 1 || !map.contains(QStringLiteral("k")))
                return {};
            current = map.value(QStringLiteral("k"));
            break;
        }
        }
    }
    return current;
}

}  // namespace

TEST_F(SerializersTest, variantDepthLimitAllowedAndRejected)
{
    constexpr int maxDepth = 64;
    const Quassel::Features features;
    const NestingKind kinds[] = {NestingKind::QVariant, NestingKind::QVariantList, NestingKind::QVariantMap};

    for (NestingKind kind : kinds) {
        // Exactly at the limit (63 wrappers + 1 leaf QVariant) succeeds.
        const QByteArray allowedWire = buildNestedVariant(kind, maxDepth);
        {
            QVariant output;
            QDataStream in(allowedWire);
            in.setVersion(QDataStream::Qt_4_2);
            ASSERT_TRUE(Serializers::deserialize(in, features, output));
            EXPECT_TRUE(in.atEnd());
            EXPECT_EQ(unwrapNestedVariant(output, kind, maxDepth).toInt(), 42);
        }

        // One level past the limit is rejected.
        const QByteArray tooDeepWire = buildNestedVariant(kind, maxDepth + 1);
        {
            QVariant output;
            QDataStream in(tooDeepWire);
            in.setVersion(QDataStream::Qt_4_2);
            EXPECT_FALSE(Serializers::deserialize(in, features, output));
        }

        // Depth counter must unwind cleanly so valid messages on the same thread succeed.
        {
            const QByteArray leafWire = buildNestedVariant(NestingKind::QVariant, 1);
            QVariant output;
            QDataStream in(leafWire);
            in.setVersion(QDataStream::Qt_4_2);
            ASSERT_TRUE(Serializers::deserialize(in, features, output));
            EXPECT_TRUE(in.atEnd());
            EXPECT_EQ(output.toInt(), 42);
        }
        {
            QVariant output;
            QDataStream in(allowedWire);
            in.setVersion(QDataStream::Qt_4_2);
            ASSERT_TRUE(Serializers::deserialize(in, features, output));
            EXPECT_TRUE(in.atEnd());
            EXPECT_EQ(unwrapNestedVariant(output, kind, maxDepth).toInt(), 42);
        }
    }
}

TEST_F(SerializersTest, variantDepthLimitInTopLevelList)
{
    constexpr int maxDepth = 64;
    const Quassel::Features features;
    const NestingKind kinds[] = {NestingKind::QVariant, NestingKind::QVariantList, NestingKind::QVariantMap};

    for (NestingKind kind : kinds) {
        const QByteArray allowedWire = wrapInTopLevelList(buildNestedVariant(kind, maxDepth));
        {
            QVariantList output;
            QDataStream in(allowedWire);
            in.setVersion(QDataStream::Qt_4_2);
            ASSERT_TRUE(Serializers::deserialize(in, features, output));
            EXPECT_TRUE(in.atEnd());
            ASSERT_EQ(output.size(), 1);
            EXPECT_EQ(unwrapNestedVariant(output.first(), kind, maxDepth).toInt(), 42);
        }

        const QByteArray tooDeepWire = wrapInTopLevelList(buildNestedVariant(kind, maxDepth + 1));
        {
            QVariantList output;
            QDataStream in(tooDeepWire);
            in.setVersion(QDataStream::Qt_4_2);
            EXPECT_FALSE(Serializers::deserialize(in, features, output));
        }

        // Subsequent valid top-level list succeeds after rejection.
        const QByteArray leafListWire = wrapInTopLevelList(buildNestedVariant(NestingKind::QVariant, 1));
        {
            QVariantList output;
            QDataStream in(leafListWire);
            in.setVersion(QDataStream::Qt_4_2);
            ASSERT_TRUE(Serializers::deserialize(in, features, output));
            EXPECT_TRUE(in.atEnd());
            ASSERT_EQ(output.size(), 1);
            EXPECT_EQ(output.first().toInt(), 42);
        }
    }
}
