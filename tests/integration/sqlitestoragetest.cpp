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

#include <QDateTime>
#include <QTimeZone>
#include <QUuid>

#include "core.h"
#include "coreidentity.h"
#include "integrationtestsupport.h"
#include "message.h"
#include "network.h"

class SqliteStorageTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        test::QuasselTestSupport::ensureInitialized(Quassel::Monolithic);
    }
};

TEST_F(SqliteStorageTest, setupInitAndValidateUser)
{
    Core core;
    core.init();

    const QString userName = QStringLiteral("integration-%1").arg(QUuid::createUuid().toString(QUuid::Id128));
    const QString password = QStringLiteral("s3cret-password");
    const QString setupError = Core::setup(userName, password, "SQLite", {}, "Database", {});

    ASSERT_TRUE(setupError.isEmpty()) << qPrintable(setupError);

    const UserId userId = Core::getUserId(userName);
    ASSERT_TRUE(userId.isValid());
    EXPECT_EQ(userId, Core::validateUser(userName, password));
    EXPECT_FALSE(Core::addUser(userName, password).isValid());

    Core::setUserSetting(userId, "integration/test-setting", QStringLiteral("stored-value"));
    EXPECT_EQ(QStringLiteral("stored-value"),
              Core::getUserSetting(userId, "integration/test-setting").toString());

    CoreIdentity identity(IdentityId{});
    identity.setToDefaults();
    const IdentityId identityId = Core::createIdentity(userId, identity);
    ASSERT_TRUE(identityId.isValid());

    NetworkInfo networkInfo;
    networkInfo.networkName = QStringLiteral("TestNet");
    networkInfo.identity = identityId;
    // Leave custom encodings cleared (null QByteArray), matching "Use Custom Encodings" unchecked
    networkInfo.codecForServer.clear();
    networkInfo.codecForEncoding.clear();
    networkInfo.codecForDecoding.clear();
    ASSERT_TRUE(Core::createNetwork(userId, networkInfo));
    ASSERT_TRUE(networkInfo.networkId.isValid());
    EXPECT_TRUE(Core::updateNetwork(userId, networkInfo));

    Core::setNetworkConnected(userId, networkInfo.networkId, true);
    const std::vector<NetworkId> connected = Core::connectedNetworks(userId);
    ASSERT_EQ(connected.size(), 1U);
    EXPECT_EQ(connected[0], networkInfo.networkId);

    const BufferInfo bufferInfo = Core::bufferInfo(userId, networkInfo.networkId, BufferInfo::ChannelBuffer, QStringLiteral("#quassel"), true);
    ASSERT_TRUE(bufferInfo.isValid());

    const QDateTime expectedTimestamp = QDateTime::fromMSecsSinceEpoch(1714567890123LL, QTimeZone::UTC);
    Message msg(expectedTimestamp,
                bufferInfo,
                Message::Plain,
                QStringLiteral("Hello SQLite backlog"),
                QStringLiteral("alice!user@host"),
                QStringLiteral("@"),
                QStringLiteral("Alice"),
                QStringLiteral("https://example.invalid/alice.png"),
                Message::None);
    ASSERT_TRUE(Core::storeMessage(msg));
    ASSERT_TRUE(msg.msgId().isValid());

    const std::vector<Message> byBuffer = Core::requestMsgs(userId, bufferInfo.bufferId());
    ASSERT_EQ(byBuffer.size(), 1U);
    EXPECT_EQ(byBuffer[0].msgId(), msg.msgId());
    EXPECT_EQ(byBuffer[0].timestamp().toMSecsSinceEpoch(), expectedTimestamp.toMSecsSinceEpoch());
    EXPECT_EQ(byBuffer[0].contents(), msg.contents());
    EXPECT_EQ(byBuffer[0].sender(), msg.sender());
    EXPECT_EQ(byBuffer[0].senderPrefixes(), msg.senderPrefixes());
    EXPECT_EQ(byBuffer[0].realName(), msg.realName());
    EXPECT_EQ(byBuffer[0].avatarUrl(), msg.avatarUrl());

    const std::vector<Message> allMsgs = Core::requestAllMsgs(userId);
    ASSERT_EQ(allMsgs.size(), 1U);
    EXPECT_EQ(allMsgs[0].timestamp().toMSecsSinceEpoch(), expectedTimestamp.toMSecsSinceEpoch());
}
