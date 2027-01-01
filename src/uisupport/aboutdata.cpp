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

#include "aboutdata.h"

#include <utility>

#include <QGuiApplication>
#include <QHash>
#include <QImage>

#include "quassel.h"
#include "translators_gen.h"

AboutPerson::AboutPerson(QString name, QString nick, QString task, QString emailAddress, QLocale::Language translatedLanguage)
    : _name(std::move(name))
    , _nick(std::move(nick))
    , _task(std::move(task))
    , _emailAddress(std::move(emailAddress))
    , _language(translatedLanguage)
{}

AboutPerson::AboutPerson(QString name, QString nick, QString task, QString emailAddress, QString translatedLocale)
    : _name(std::move(name))
    , _nick(std::move(nick))
    , _task(std::move(task))
    , _emailAddress(std::move(emailAddress))
    , _language(QLocale(translatedLocale).language())
    , _translatedLocale(std::move(translatedLocale))
{}

QString AboutPerson::name() const
{
    return _name;
}

QString AboutPerson::nick() const
{
    return _nick;
}

QString AboutPerson::task() const
{
    return _task;
}

QString AboutPerson::emailAddress() const
{
    return _emailAddress;
}

QLocale::Language AboutPerson::translatedLanguage() const
{
    return _language;
}

QString AboutPerson::translatedLocale() const
{
    return _translatedLocale;
}

QString AboutPerson::prettyName() const
{
    if (!name().isEmpty() && !nick().isEmpty())
        return name() + " (" + nick() + ')';

    if (name().isEmpty() && !nick().isEmpty())
        return nick();

    return name();
}

/**************************************************************************************************/

AboutData::AboutData(QObject* parent)
    : QObject(parent)
{}

QList<AboutPerson> AboutData::authors() const
{
    return _authors;
}

QList<AboutPerson> AboutData::credits() const
{
    return _credits;
}

QList<AboutPerson> AboutData::translators() const
{
    return _translators;
}

AboutData& AboutData::addAuthor(const AboutPerson& author)
{
    _authors.append(author);
    return *this;
}

AboutData& AboutData::addAuthors(std::initializer_list<AboutPerson> authors)
{
    _authors.append(authors);
    return *this;
}

AboutData& AboutData::addCredit(const AboutPerson& credit)
{
    _credits.append(credit);
    return *this;
}

AboutData& AboutData::addCredits(std::initializer_list<AboutPerson> credits)
{
    _credits.append(credits);
    return *this;
}

AboutData& AboutData::addTranslator(const AboutPerson& translator)
{
    _translators.append(translator);
    return *this;
}

AboutData& AboutData::addTranslators(std::initializer_list<AboutPerson> translators)
{
    _translators.append(translators);
    return *this;
}

QString AboutData::languageName(const QString& localeCode)
{
    const QLocale locale(localeCode);
    if (locale.language() == QLocale::C) {
        return localeCode;
    }

    const QString lang = QLocale::languageToString(locale.language());
    if ((localeCode.contains(QLatin1Char('_')) || localeCode.contains(QLatin1Char('-')))
        && locale.territory() != QLocale::AnyTerritory) {
        return QStringLiteral("%1 (%2)").arg(lang, QLocale::territoryToString(locale.territory()));
    }
    return lang;
}

#ifdef HAVE_KF6

KAboutData AboutData::kAboutData() const
{
    KAboutData aboutData(Quassel::buildInfo().applicationName, tr("Quassel IRC"), Quassel::buildInfo().plainVersionString);
    aboutData.addLicense(KAboutLicense::GPL_V2);
    aboutData.addLicense(KAboutLicense::GPL_V3);
    aboutData.setShortDescription(tr("A modern, distributed IRC client"));
    aboutData.setProgramLogo(QVariant::fromValue(QImage(":/pics/quassel-logo.png")));
    aboutData.setBugAddress("https://bugs.quassel-irc.org/projects/quassel-irc/issues/new");
    aboutData.setOrganizationDomain(Quassel::buildInfo().organizationDomain.toUtf8());
    aboutData.setDesktopFileName(QGuiApplication::desktopFileName());

    for (const auto& person : authors()) {
        aboutData.addAuthor(person.prettyName(), person.task(), person.emailAddress());
    }

    for (const auto& person : credits()) {
        aboutData.addCredit(person.prettyName(), person.task(), person.emailAddress());
    }

    const QLocale uiLocale;
    const QString exactCode = uiLocale.name();
    QStringList exactNames;
    QStringList exactEmails;
    QStringList langNames;
    QStringList langEmails;
    for (const auto& person : translators()) {
        if (person.translatedLocale() == exactCode) {
            exactNames.append(person.prettyName());
            exactEmails.append(person.emailAddress());
        }
        else if (person.translatedLanguage() == uiLocale.language()) {
            langNames.append(person.prettyName());
            langEmails.append(person.emailAddress());
        }
    }
    if (!exactNames.isEmpty()) {
        aboutData.setTranslator(exactNames.join(QStringLiteral(", ")), exactEmails.join(QStringLiteral(", ")));
    }
    else if (!langNames.isEmpty()) {
        aboutData.setTranslator(langNames.join(QStringLiteral(", ")), langEmails.join(QStringLiteral(", ")));
    }

    return aboutData;
}

#endif

/**************************************************************************************************/

/*
 * NOTE: The list of contributors was retrieved from the Git history, while translator credits are
 *       maintained automatically in po/translators.json (from Transifex .po headers).
 *       If you find wrong data for yourself, want your nickname and/or mail addresses added or
 *       removed, or feel left out or unfairly credited, please don't hesitate to let us know! We
 *       do want to credit everyone who has contributed to Quassel development.
 */

void AboutData::setQuasselPersons(AboutData* aboutData)
{
    aboutData->addAuthors({
        {"Manuel Nickschas", "Sputnick", tr("Project founder, lead developer"), "sputnick@quassel-irc.org"},
        {"Marcus Eggenberger", "EgS", tr("Project motivator, lead developer"), "egs@quassel-irc.org"},
        {"Alexander von Renteln", "phon", tr("Former lead developer"), "phon@quassel-irc.org"},
        {"Daniel Albers", "al", tr("Master of Translation, many fixes and enhancements, Travis support")},
        {"Sebastian Goth", "seezer", tr("Many features, fixes and improvements")},
        {"Bas Pape", "Tucos", tr("Many fixes and improvements, bug and patch triaging, community support")},
        {"Shane Synan", "digitalcircuit", tr("IRCv3 support, documentation, many other improvements, testing, outstanding PRs")},
        {"Janne Koschinski", "justJanne", tr("Quasseldroid, architecture, (mobile) performance, many other improvements and fixes, testing")},
    });

    aboutData->addCredits(
        {{"A. V. Lukyanov", "", tr("OSX UI improvements")},
         {"A. Wilcox", "", tr("Fixes")},
         {"Adam Harwood", "2kah", tr("Chatview improvements")},
         {"Adam Tulinius", "adamt", tr("Early beta tester and bughunter")},
         {"Adriaan de Groot", "", tr("Build system fixes")},
         {"Alex Ingram", "", tr("Database performance improvements")},
         {"Alex McGrath", "", tr("UI improvements")},
         {"Alexander Stein", "", tr("Tray icon fix")},
         {"Alf Gaida", "agaida", tr("Language improvements")},
         {"Allan Jude", "", tr("Documentation improvements")},
         {"", "alturiak", tr("Various improvements")},
         {"Andrew Brown", "", tr("Fixes")},
         {"Aurélien Gâteau", "agateau", tr("Message indicator support")},
         {"Awad Mackie", "firesock", tr("Chatview improvements")},
         {"Armin K", "", tr("Build system fix")},
         {"", "Ayonix", tr("Build system fix")},
         {"Benjamin Zeller", "zbenjamin", tr("Windows build system fixes")},
         {"Ben Rosser", "", tr("AppData metadata, LDAP support")},
         {"Bernhard Scheirle", "", tr("Nicer tooltips, spell check and other improvements")},
         {"Bruno Brigras", "", tr("Crash fixes")},
         {"Celeste Paul", "seele", tr("Usability review")},
         {"Chris Fuenty", "stitch", tr("SASL support")},
         {"Chris Holland", "Shade / Zren", tr("Various improvements")},
         {"Chris Le Sueur", "Fish-Face", tr("Various fixes and improvements")},
         {"Chris Moeller", "kode54", tr("Various fixes and improvements")},
         {"Christian Schwarz", "", tr("Settings fixes")},
         {"Daniel Meltzer", "hydrogen", tr("Various fixes and improvements")},
         {"Daniel Pielmeier", "billie", tr("Gentoo maintainer")},
         {"Daniel Schaal", "", tr("Certificate handling improvements")},
         {"Daniel Silverstone", "", tr("Fixes")},
         {"Daniel Steinmetz", "son", tr("Early beta tester and bughunter (on Vista™!)")},
         {"David Planella", "", tr("Translation system fixes")},
         {"David Roden", "Bombe", tr("Fixes")},
         {"David Sansome", "", tr("OSX Notification Center support")},
         {"Deniz Türkoglu", "", tr("Mac fixes")},
         {"Dennis Schridde", "devurandom", tr("D-Bus notifications")},
         {"Diego Pettenò", "Flameeyes", tr("Build system improvements")},
         {"Dirk Rettschlag", "MarcLandis", tr("Formatting support and other input line improvements, many other fixes")},
         {"Drew Patridge", "LinuxDolt", tr("BluesTheme stylesheet")},
         {"Felix Geyer", "debfx", tr("Certificate handling improvements")},
         {"Florent Castelli", "", tr("Sanitize topic handling, twitch.tv support")},
         {"Gryllida A", "gry", tr("IRC parser improvements")},
         {"György Balló", "", tr("Fixes")},
         {"Hannah von Reth", "TheOneRing", tr("Windows build support and Appveyor maintenance, snorenotify backend")},
         {"Harald Fernengel", "harryF", tr("Initial Qt5 support")},
         {"Harald Sitter", "apachelogger", tr("{Ku|U}buntu packager, motivator, promoter")},
         {"Hendrik Leppkes", "nevcairiel", tr("Various features and improvements")},
         {"Henning Rohlfs", "honk", tr("Various fixes")},
         {"J-P Nurmi", "", tr("Various fixes")},
         {"Jaak Ristioja", "", tr("Bugfixes")},
         {"Jan Alexander Steffens", "heftig", tr("Fixes")},
         {"Jason Joyce", "", tr("Python improvements")},
         {"Jason Lynch", "", tr("Bugfixes")},
         {"Javier Llorente", "", tr("Proxy improvements")},
         {"Jay Colson", "", tr("Postgres improvements")},
         {"Jens Arnold", "amiconn", tr("Postgres migration fixes")},
         {"Jerome Leclanche", "Adys", tr("Context menu fixes")},
         {"Jesper Thomschütz", "", tr("Various fixes")},
         {"Johannes Huber", "johu", tr("Many fixes and improvements, bug triaging")},
         {"John Hand", "nox", tr("Original \"All-Seeing Eye\" logo")},
         {"Jonas Heese", "Dante", tr("Project founder, various improvements")},
         {"Joshua T Corbin", "tvakah", tr("Various fixes")},
         {"Jussi Schultink", "jussi01", tr("Tireless tester, {Ku|U}buntu tester and lobbyist, liters of delicious Finnish alcohol")},
         {"K. Ernest Lee", "iFire", tr("Qt5 porting help, Travis CI setup")},
         {"Kai Uwe Broulik", "", tr("Various fixes")},
         {"Kimmo Huoman", "kipe", tr("Buffer merge improvements")},
         {"Konstantin Bläsi", "", tr("Fixes")},
         {"Lee Starnes", "", tr("Improvements")},
         {"Leo Franchi", "", tr("OSX improvements")},
         {"Luke Faraone", "", tr("Documentation fixes")},
         {"Manuel Rüger", "", tr("IRC network list updates")},
         {"Marcin Jabrzyk", "", tr("Improvements")},
         {"Marco Genise", "kaffeedoktor", tr("Ideas, hacking, initial motivation")},
         {"Martin Sandsmark", "sandsmark", tr("Many fixes and improvements, Sonnet support, QuasselDroid")},
         {"Matt Schatz", "genius3000", tr("Various fixes")},
         {"Mattia Basaglia", "", tr("Fixes")},
         {"Michael Groh", "brot", tr("Fixes")},
         {"Michael Kedzierski", "ycros", tr("Mac fixes")},
         {"Michael Marley", "mamarley", tr("Many fixes and improvements; Ubuntu PPAs")},
         {"Michał Sochoń", "", tr("SQL improvements")},
         {"Nicolas Cornu", "", tr("Wayland fixes")},
         {"Nuno Pinheiro", "", tr("Tons of Oxygen icons including the Quassel logo")},
         {"Patrick Lauer", "bonsaikitten", tr("Gentoo maintainer")},
         {"Paul Klumpp", "Haudrauf", tr("Initial design and main window layout")},
         {"Pavel Volkovitskiy", "int", tr("Early beta tester and bughunter")},
         {"Pete Beardmore", "elbeardmorez", tr("Linewrap for input line")},
         {"Petr Bena", "", tr("Performance improvements and cleanups")},
         {"", "phuzion", tr("Various fixes")},
         {"Pierre-Hugues Husson", "", tr("/print command")},
         {"Pierre Schweitzer", "", tr("Performance improvements")},
         {"Rafael Kitover", "", tr("CMake fixes")},
         {"Ramanathan Sivagurunathan", "", tr("Bugfixes")},
         {"Raul Salinas-Monteagudo", "", tr("Fixes")},
         {"Rolf Eike Beer", "DerDakon", tr("Build system improvements")},
         {"Rolf Michael Bislin", "romibi", tr("Windows build support, automated OSX builds in Travis, various improvements")},
         {"Roscoe van Wyk", "", tr("Bugfixes")},
         {"Rüdiger Sonderfeld", "ruediger", tr("Emacs keybindings")},
         {"Ryan Bales", "selabnayr", tr("Improvements")},
         {"Sai Nane", "esainane", tr("Various fixes")},
         {"", "salnx", tr("Highlight configuration improvements")},
         {"Scott Kitterman", "ScottK", tr("Debian/Kubuntu packager, (packaging/build system) bughunter")},
         {"Sebastian Meyer", "", tr("Bugfixes")},
         {"Sebastien Fricker", "", tr("Audio backend improvements")},
         {"Sjors Gielen", "dazjorz", tr("Bugfixes")},
         {"Steve Groesz", "wolfpackmars2", tr("Documentation improvements")},
         {"Sven Anderson", "", tr("Database performance improvements")},
         {"Svetlana Tkachenko", "gry", tr("Alias improvements")},
         {"Terje Andersen", "tan", tr("Documentation")},
         {"Thomas Hogh", "Datafreak", tr("Former Windows builder")},
         {"Thomas Müller", "", tr("Fixes, Debian packaging")},
         {"Tim Schumacher", "xAFFE", tr("Fixes and feedback")},
         {"Veeti Paananen", "", tr("Certificate handling improvements")},
         {"Vitor Luis", "PeGaSuS-Coder", tr("Improvements")},
         {"Weng Xuetian", "wengxt", tr("Build system fix")},
         {"Willem Jan Palenstijn", "", tr("Fixes")},
         {"Wolfgang Müller", "wylfen", tr("Logger fixes")},
         {"Yaohan Chen", "hagabaka", tr("Network detection improvements")}});

    QHash<QString, QString> langLabels;
    for (const auto& entry : QuasselTranslators::kEntries) {
        const QString locale = QString::fromUtf8(entry.locale);
        auto it = langLabels.find(locale);
        if (it == langLabels.end()) {
            it = langLabels.insert(locale, languageName(locale));
        }
        aboutData->addTranslator(
            AboutPerson{QString::fromUtf8(entry.name), QString::fromUtf8(entry.nick), tr("%1 translation").arg(it.value()), QString(), locale});
    }
}
