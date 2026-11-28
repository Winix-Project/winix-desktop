// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "coreexport.h"
#include <QUrl>
#include <functional>
class QMenu;
namespace WinixDesktop {
WINIX_DESKTOP_CORE_EXPORT void addOfficeTemplates(QMenu &menu, const QUrl &directory, std::function<void(const QString &,const QString &)> create = {});
}
