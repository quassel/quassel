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

#include "posixsignalwatcher.h"

#include <fcntl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>

#include <QDebug>
#include <QSocketNotifier>

int PosixSignalWatcher::_sockpair[2];

PosixSignalWatcher::PosixSignalWatcher(QObject* parent)
    : AbstractSignalWatcher{parent}
{
    if (::socketpair(AF_UNIX, SOCK_STREAM, 0, _sockpair)) {
        qWarning() << "Could not setup POSIX signal watcher:" << ::strerror(errno);
        return;
    }

    // Never allow the signal handler's write() to block if signals arrive faster
    // than the main thread can drain the socket.
    int flags = ::fcntl(_sockpair[0], F_GETFL, 0);
    if (flags != -1) {
        ::fcntl(_sockpair[0], F_SETFL, flags | O_NONBLOCK);
    }

    _notifier = new QSocketNotifier(_sockpair[1], QSocketNotifier::Read, this);
    connect(_notifier, &QSocketNotifier::activated, this, &PosixSignalWatcher::onNotify);
    _notifier->setEnabled(true);

    // Only catch asynchronous signals here. Synchronous crash signals (SIGABRT,
    // SIGSEGV, SIGBUS) cannot be deferred via a socketpair to the Qt event loop:
    // returning from the handler re-executes the faulting instruction (or hangs
    // on a full socket/lock) and suppresses native OS crash reporters.
    registerSignal(SIGINT);
    registerSignal(SIGTERM);
    registerSignal(SIGHUP);
}

void PosixSignalWatcher::registerSignal(int signal)
{
    struct sigaction sigact;
    sigact.sa_handler = PosixSignalWatcher::signalHandler;
    sigact.sa_flags = 0;
    sigemptyset(&sigact.sa_mask);
    sigact.sa_flags |= SA_RESTART;
    if (sigaction(signal, &sigact, nullptr)) {
        qWarning() << "Could not register handler for POSIX signal:" << ::strerror(errno);
    }
}

void PosixSignalWatcher::signalHandler(int signal)
{
    auto bytes = ::write(_sockpair[0], &signal, sizeof(signal));
    Q_UNUSED(bytes)
}

void PosixSignalWatcher::onNotify(int sockfd)
{
    int signal;
    auto bytes = ::read(sockfd, &signal, sizeof(signal));
    Q_UNUSED(bytes)
    qInfo() << "Caught signal" << signal;

    switch (signal) {
    case SIGHUP:
        emit handleSignal(Action::Reload);
        break;
    case SIGINT:
    case SIGTERM:
        emit handleSignal(Action::Terminate);
        break;
    default:
        ;
    }
}
