/* BEGIN_COMMON_COPYRIGHT_HEADER
 * (c)LGPL2+
 *
 * LXQt - a lightweight, Qt based, desktop toolset
 * https://lxqt.org
 *
 * Copyright: 2011-2012 Razor team
 * Authors:
 *   Petr Vanek <petr@scribus.info>
 *
 * This program or library is free software; you can redistribute it
 * and/or modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.

 * You should have received a copy of the GNU Lesser General
 * Public License along with this library; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA
 *
 * END_COMMON_COPYRIGHT_HEADER */

// Modified 2026-12-17 for clavis-polkit (Qt 6 session agent and dialog).
#include "policykitagent.h"

#include <PolkitQt1/Subject>
#include <QApplication>
#include <QCommandLineParser>
#include <QLocale>
#include <QTranslator>
#include <unistd.h>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("clavis-polkit"));
    app.setDesktopFileName(QStringLiteral("clavis-polkit"));
    app.setApplicationVersion(QStringLiteral(CLAVIS_VERSION));
    app.setQuitOnLastWindowClosed(false);

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Clavis Polkit authentication agent"));
    parser.addVersionOption();
    parser.addHelpOption();
    parser.process(app);

    QTranslator translator;
    if (translator.load(QLocale(), QStringLiteral("clavis-polkit"), QStringLiteral("_"),
                        QStringLiteral(":/i18n")))
        app.installTranslator(&translator);

    const PolkitQt1::UnixSessionSubject session(getpid());
    if (!session.isValid()) {
        qCritical("No login session found for clavis-polkit.");
        return 1;
    }
    Clavis::PolicykitAgent agent;
    if (!agent.registerListener(session, QStringLiteral("/org/clavis/PolicyKit1/AuthenticationAgent"))) {
        qCritical("Cannot register clavis-polkit. Check the session and other running agents.");
        return 1;
    }
    return app.exec();
}
