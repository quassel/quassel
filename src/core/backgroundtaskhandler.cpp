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

#include "backgroundtaskhandler.h"

#include "core.h"
#include "coresession.h"

BackgroundTaskHandler::BackgroundTaskHandler(CoreSession* coreSession)
    : QObject(nullptr),
    _coreSession(coreSession) {
    _workerThread.start();
    moveToThread(&_workerThread);
}

BackgroundTaskHandler::~BackgroundTaskHandler()
{
    _workerThread.quit();
    _workerThread.wait();
}

void BackgroundTaskHandler::deleteBuffer(BufferId bufferId) {
    QThread::sleep(10);
    Core::removeBuffer(_coreSession->user(), bufferId);
    QThread::sleep(10);
    emit onBufferDeleted(bufferId);
}