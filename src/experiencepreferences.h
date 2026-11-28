// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <KSharedConfig>
#include <KConfigGroup>
namespace WinixDesktop {
inline bool experience(const char *key) {
    return KSharedConfig::openConfig(QStringLiteral("winixdesktoprc"))->group(QStringLiteral("Experience")).readEntry(key,true);
}
inline bool inlineNaming() { return experience("InlineNewItemNaming"); }
}
