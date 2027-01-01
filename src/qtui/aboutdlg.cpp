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

#include "aboutdlg.h"

#include <QDateTime>
#include <QMap>
#include <QPixmap>
#include <QStringList>

#include "aboutdata.h"
#include "icon.h"
#include "quassel.h"
#include "util.h"

AboutDlg::AboutDlg(QWidget* parent)
    : QDialog(parent)
    , _aboutData(new AboutData(this))
{
    AboutData::setQuasselPersons(_aboutData);

    ui.setupUi(this);
    ui.quasselLogo->setPixmap(QPixmap{":/pics/quassel-64.svg"});  // don't let the icon theme affect our logo here

    QString versionDate;
    if (Quassel::buildInfo().commitDate.isEmpty()) {
        // This shouldn't happen, but sometimes the packaging environment cannot set a proper
        // date/time.  Add a fallback just in case.
        versionDate = QString("<i>%1</i>").arg(tr("Unknown date"));
    }
    else {
        versionDate = tryFormatUnixEpoch(Quassel::buildInfo().commitDate, QLocale::ShortFormat);
    }
    ui.versionLabel->setText(QString(tr("<b>Version:</b> %1<br>"
                                        "<b>Version date:</b> %2<br>"
                                        "<b>Protocol version:</b> %3"))
                                 .arg(Quassel::buildInfo().fancyVersionString)
                                 .arg(versionDate)
                                 .arg(Quassel::buildInfo().protocolVersion));
    ui.aboutTextBrowser->setHtml(about());
    ui.authorTextBrowser->setHtml(authors());
    ui.contributorTextBrowser->setHtml(contributors());
    ui.translatorTextBrowser->setHtml(translators());
    ui.thanksToTextBrowser->setHtml(thanksTo());

    setWindowIcon(icon::get("quassel"));
}

QString AboutDlg::about() const
{
    QString res{tr("<b>A modern, distributed IRC Client</b><br><br>"
                   "&copy;%1 by the Quassel Project<br>"
                   "<a href=\"https://quassel-irc.org\">https://quassel-irc.org</a><br>"
                   "<a href=\"irc://irc.libera.chat/quassel\">#quassel</a> on <a href=\"https://libera.chat\">Libera Chat</a><br><br>"
                   "Quassel IRC is dual-licensed under <a href=\"https://www.gnu.org/licenses/gpl-2.0.txt\">GPLv2</a> and "
                   "<a href=\"https://www.gnu.org/licenses/gpl-3.0.txt\">GPLv3</a>.<br>"
                   "<a href=\"https://api.kde.org/frameworks/breeze-icons/html\">Breeze icon theme</a> &copy; Uri Herrera and others, "
                   "licensed under the "
                   "<a href=\"https://github.com/KDE/breeze-icons/blob/21ffd9b/COPYING-ICONS\">LGPLv3</a>.<br>"
                   "<a href=\"https://api.kde.org/frameworks/oxygen-icons5/html\">Oxygen icon theme</a> &copy; Nuno Pinheiro and others, "
                   "licensed under the "
                   "<a href=\"https://github.com/KDE/oxygen-icons/blob/master/COPYING\">LGPLv3</a>.<br><br>"
                   "Please use <a href=\"https://bugs.quassel-irc.org\">https://bugs.quassel-irc.org</a> to report bugs.")
                    .arg("2005-2027")};

    return res;
}

QString AboutDlg::authors() const
{
    QString res{tr("Quassel IRC is mainly developed by:") + "<dl>"};
    for (auto&& person : _aboutData->authors()) {
        res.append("<dt><b>" + person.prettyName() + "</b></dt><dd>");
        if (!person.emailAddress().isEmpty())
            res.append("<a href=\"mailto:" + person.emailAddress() + "\">" + person.emailAddress() + "</a><br>");
        res.append("<i>" + person.task() + "</i><br></dd>");
    }
    res.append("</dl>");
    return res;
}

QString AboutDlg::contributors() const
{
    QString res{tr("We would like to thank the following contributors (in alphabetical order) and everybody we forgot to mention here:")
                + "<br><dl>"};
    for (auto&& person : _aboutData->credits()) {
        res.append("<dt><b>" + person.prettyName() + "</b></dt><dd><i>" + person.task() + "</i><br></dd>");
    }
    res.append("</dl>"
               + tr("...and anybody else finding and reporting bugs, giving feedback, helping others and being part of the community!"));
    return res;
}

QString AboutDlg::translators() const
{
    QMap<QString, QStringList> byLanguage;
    for (const auto& person : _aboutData->translators()) {
        const QString lang = AboutData::languageName(person.translatedLocale());
        byLanguage[lang].append(person.prettyName().toHtmlEscaped());
    }

    if (byLanguage.isEmpty()) {
        return tr("Quassel IRC is translated by volunteers on <a href=\"https://app.transifex.com/quassel/quassel/\">Transifex</a>.");
    }

    QString res{tr("Quassel IRC has been translated by the following contributors (grouped by language):") + "<br><dl>"};
    for (auto it = byLanguage.constBegin(); it != byLanguage.constEnd(); ++it) {
        res.append("<dt><b>" + it.key().toHtmlEscaped() + "</b></dt><dd>" + it.value().join(QStringLiteral(", ")) + "<br></dd>");
    }
    res.append("</dl>"
               + tr("Want to help translate Quassel IRC into your language? Join us on "
                    "<a href=\"https://app.transifex.com/quassel/quassel/\">Transifex</a>!"));
    return res;
}

QString AboutDlg::thanksTo() const
{
    QString res{tr("Special thanks goes to:")
                + "<br>"
                  "<table>"
                  "<tr><td rowspan='2' valign='middle'><img src=':/pics/quassel-eye.png'>&nbsp;</td>"
                  "<td><b>John \"nox\" Hand</b></td></tr>"
                  "<tr><td><i>"
                + tr("for the original Quassel logo - The All-Seeing Eye")
                + "</i></td></tr>"
                  "<tr/>"
                  "<tr><td rowspan='2' valign='middle'><img src=':/pics/quassel-oxygen-32.png'></td>"
                  "<td><b>Nuno Pinheiro</b></td></tr>"
                  "<tr><td><i>"
                + tr("for the Oxygen Quassel logo")
                + "</i></td></tr>"
                  "<tr/>"
                  "<tr><td rowspan='2' valign='middle'><img src=':/pics/kde-vdg.png'></td>"
                  "<td><b><a href='https://vdesign.kde.org'>The KDE Visual Design Group</a></b></td></tr>"
                  "<tr><td><i>"
                + tr("for the amazing Breeze and Oxygen icon themes")
                + "</i></td></tr>"
                  "<tr/>"
                  "<tr><td rowspan='2' valign='middle'><img src=':/pics/qt-logo-32.png'></td>"
                  "<td><b><a href='https://www.qt.io/'>The Qt Company</a></b> (formerly known as Qt Software, Nokia, Trolltech)</td></tr>"
                  "<tr><td><i>"
                + tr("for creating an awesome framework, and for sponsoring development with Greenphones, N810s, N950s and more")
                + "</i></td></tr>"
                  "</table>"};

    return res;
}
