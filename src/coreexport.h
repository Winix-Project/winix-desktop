// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QtCore/qglobal.h>

// Only this interface crosses the private core/adapter boundary. Qt and STL
// implementation templates must remain local to each SDK-built component.
#ifdef WINIX_DESKTOP_CORE_BUILD
#define WINIX_DESKTOP_CORE_EXPORT Q_DECL_EXPORT
#else
#define WINIX_DESKTOP_CORE_EXPORT Q_DECL_IMPORT
#endif
