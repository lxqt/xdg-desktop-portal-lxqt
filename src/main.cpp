/* BEGIN_COMMON_COPYRIGHT_HEADER
 * (c)LGPL2+
 *
 * LXQt - a lightweight, Qt based, desktop toolset
 * https://lxqt-project.org
 *
 * Copyright: 2016 Red Hat Inc
 * Copyright: 2016 Jan Grulich <jgrulich@redhat.com>
 * Copyright: 2021~ LXQt team
 * Authors:
 *   Palo Kisa <palo.kisa@gmail.com>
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

#include <QApplication>
#include <QDBusConnection>
#include <QLoggingCategory>

#include <unistd.h>

#include "desktopportal.h"

Q_LOGGING_CATEGORY(XdgDesktopPortalLxqt, "xdp-lxqt")

static QtMessageHandler defaultMessageHandler = nullptr;

// Without a usable display, no platform plugin is loaded and Qt aborts inside the QApplication
// constructor. Exit cleanly instead.
static void exitOnFatal(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    defaultMessageHandler(type, context, msg);
    if (type == QtFatalMsg && QGuiApplication::platformName().isEmpty())
        _exit(1);
}

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);
    defaultMessageHandler = qInstallMessageHandler(exitOnFatal);
    QApplication a{argc, argv};
    qInstallMessageHandler(defaultMessageHandler);
    a.setApplicationName(QStringLiteral("xdg-desktop-portal-lxqt"));
    a.setQuitOnLastWindowClosed(false);

    QDBusConnection sessionBus = QDBusConnection::sessionBus();

    if (sessionBus.registerService(QStringLiteral("org.freedesktop.impl.portal.desktop.lxqt"))) {
        const auto desktopPortal = new LXQt::DesktopPortal{&a};
        if (sessionBus.registerObject(QStringLiteral("/org/freedesktop/portal/desktop"), desktopPortal, QDBusConnection::ExportAdaptors)) {
            qCDebug(XdgDesktopPortalLxqt) << "Desktop portal registered successfully";
        } else {
            qCDebug(XdgDesktopPortalLxqt) << "Failed to register desktop portal";
        }
    } else {
        qCDebug(XdgDesktopPortalLxqt) << "Failed to register org.freedesktop.impl.portal.desktop.lxqt service";
        return 1;
    }

    // Quit when the session bus goes away, otherwise the process is left running forever.
    sessionBus.connect(QString(), QStringLiteral("/org/freedesktop/DBus/Local"),
                       QStringLiteral("org.freedesktop.DBus.Local"), QStringLiteral("Disconnected"),
                       &a, SLOT(quit()));

    return a.exec();
}
