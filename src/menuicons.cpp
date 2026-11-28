// SPDX-License-Identifier: GPL-2.0-or-later
#include "menuicons.h"
#include <QFile>
static void initializeMenuResources() { Q_INIT_RESOURCE(templates); }
namespace WinixDesktop {
QIcon newItemIcon(const QString &name) {
    static const bool initialized=[] { initializeMenuResources();return true; }();
    Q_UNUSED(initialized)
    const auto path=QStringLiteral(":/winixdesktop/icons/")+name+QStringLiteral(".svg");
    return QFile::exists(path)?QIcon(path):QIcon::fromTheme(name);
}
}
