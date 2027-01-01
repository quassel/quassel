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

#include "testglobal.h"

#include <algorithm>
#include <atomic>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QMetaObject>
#include <QObject>
#include <QSignalSpy>
#include <QThread>
#include <QTimer>

#include "client.h"
#include "core.h"
#include "coreconnection.h"
#include "integrationtestsupport.h"

namespace {

class ThreadedCoreHarness
{
public:
    Core* start()
    {
        Q_ASSERT(!_core);

        _exitRequested.store(false);
        _core = new Core{};
        _core->moveToThread(&_thread);
        QObject::connect(
            _core,
            &Core::exitRequested,
            _core,
            [this]() { _exitRequested.store(true); },
            Qt::DirectConnection);
        QObject::connect(&_thread, &QThread::started, _core, &Core::initAsync);
        QObject::connect(&_thread, &QThread::finished, _core, &QObject::deleteLater);
        _thread.start();
        return _core;
    }

    Core* core() const
    {
        return _core;
    }

    bool exitRequested() const
    {
        return _exitRequested.load();
    }

    bool shutdownAndWait(int timeout = 15000)
    {
        if (!_core || !_thread.isRunning()) {
            return true;
        }

        QElapsedTimer elapsed;
        elapsed.start();

        QObject receiver;
        QEventLoop loop;
        QTimer timeoutTimer;
        timeoutTimer.setSingleShot(true);
        QObject::connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);

        bool didShutdown = false;
        QObject::connect(
            _core,
            &Core::shutdownComplete,
            &receiver,
            [&didShutdown, &loop]() {
                didShutdown = true;
                loop.quit();
            },
            Qt::QueuedConnection);

        QMetaObject::invokeMethod(
            _core,
            [core = _core]() { core->shutdown(); },
            Qt::QueuedConnection);

        timeoutTimer.start(timeout);
        if (!didShutdown) {
            loop.exec();
        }

        _thread.quit();

        const int remaining = std::max(0, timeout - static_cast<int>(elapsed.elapsed()));
        bool threadStopped = _thread.wait(remaining);
        if (!threadStopped) {
            threadStopped = _thread.wait(5000);
        }
        if (threadStopped) {
            _core = nullptr;
        }

        QCoreApplication::processEvents();
        return didShutdown && threadStopped;
    }

    ~ThreadedCoreHarness()
    {
        shutdownAndWait();
    }

private:
    QThread _thread;
    Core* _core{nullptr};
    std::atomic<bool> _exitRequested{false};
};

}  // namespace

class MonolithicLifecycleTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        test::QuasselTestSupport::ensureInitialized(Quassel::Monolithic);
    }
};

TEST_F(MonolithicLifecycleTest, threadedInternalCoreStartsSynchronizesAndShutsDown)
{
    ThreadedCoreHarness coreHarness;
    Core* core = coreHarness.start();
    ASSERT_TRUE(core);

    {
        Client client(test::QuasselTestSupport::createTestUi());
        test::InternalCoreConnectionBridge bridge(core);

        QSignalSpy connectedSpy(&client, &Client::connected);
        QSignalSpy errorSpy(Client::coreConnection(), &CoreConnection::connectionError);

        ASSERT_TRUE(Client::coreConnection()->connectToCore());

        if (!Client::isConnected()) {
            ASSERT_TRUE(connectedSpy.wait(15000));
        }

        EXPECT_TRUE(Client::isConnected());
        EXPECT_TRUE(Client::internalCore());
        EXPECT_EQ(CoreConnection::Synchronized, Client::coreConnection()->state());
        EXPECT_NE(nullptr, Client::bufferSyncer());
        EXPECT_TRUE(errorSpy.isEmpty());
    }

    QCoreApplication::sendPostedEvents(nullptr, 0);
    QCoreApplication::processEvents();

    EXPECT_TRUE(coreHarness.shutdownAndWait());
    EXPECT_FALSE(coreHarness.exitRequested());
}
