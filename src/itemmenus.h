// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "coreexport.h"
#include <KFileItem>
#include <QMenu>
namespace WinixDesktop {
// Independent snapshot of Explorer's menu profiles, adapted to Plasma actions.
WINIX_DESKTOP_CORE_EXPORT QString itemSurface(const KFileItemList &items);
WINIX_DESKTOP_CORE_EXPORT bool managedDesktopShortcuts(const KFileItemList &items);
WINIX_DESKTOP_CORE_EXPORT QString commandKey(const QAction &action);
WINIX_DESKTOP_CORE_EXPORT void arrangeItemMenu(QMenu &menu,const QString &surface,bool managedShortcuts=false);
}
