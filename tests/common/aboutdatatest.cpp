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

#include "aboutdata.h"
#include "testglobal.h"

TEST(AboutDataTest, languageNameFormatting)
{
    EXPECT_EQ(AboutData::languageName(QStringLiteral("de")), QStringLiteral("German"));
    EXPECT_EQ(AboutData::languageName(QStringLiteral("pt")), QStringLiteral("Portuguese"));
    EXPECT_EQ(AboutData::languageName(QStringLiteral("pt_BR")), QStringLiteral("Portuguese (Brazil)"));
    EXPECT_EQ(AboutData::languageName(QStringLiteral("en_GB")), QStringLiteral("English (United Kingdom)"));
    EXPECT_EQ(AboutData::languageName(QStringLiteral("zh_CN")), QStringLiteral("Chinese (China)"));
}

TEST(AboutDataTest, translatorPersonAccessors)
{
    const AboutPerson named(QStringLiteral("Martin Mayer"),
                            QStringLiteral("m4yer"),
                            QStringLiteral("German translation"),
                            QString(),
                            QStringLiteral("de"));
    EXPECT_EQ(named.prettyName(), QStringLiteral("Martin Mayer (m4yer)"));
    EXPECT_EQ(named.translatedLocale(), QStringLiteral("de"));
    EXPECT_EQ(named.translatedLanguage(), QLocale::German);

    const AboutPerson nickOnly(QString(),
                               QStringLiteral("Hightension"),
                               QStringLiteral("German translation"),
                               QString(),
                               QStringLiteral("de"));
    EXPECT_EQ(nickOnly.prettyName(), QStringLiteral("Hightension"));

    const AboutPerson regional(QStringLiteral("Pedro Araujo"),
                               QStringLiteral("Pad"),
                               QStringLiteral("Portuguese (Brazil) translation"),
                               QString(),
                               QStringLiteral("pt_BR"));
    EXPECT_EQ(regional.translatedLocale(), QStringLiteral("pt_BR"));
    EXPECT_EQ(regional.translatedLanguage(), QLocale::Portuguese);

    AboutData data;
    data.addTranslators({named, nickOnly, regional});
    ASSERT_EQ(data.translators().size(), 3);
    EXPECT_EQ(data.translators()[2].prettyName(), QStringLiteral("Pedro Araujo (Pad)"));
}

TEST(AboutDataTest, setQuasselPersonsPopulatesAuthorsAndCredits)
{
    AboutData data;
    AboutData::setQuasselPersons(&data);

    EXPECT_FALSE(data.authors().isEmpty());
    EXPECT_FALSE(data.credits().isEmpty());
}
