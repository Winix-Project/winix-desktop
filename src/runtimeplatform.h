// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QString>
#include <QStringList>
namespace WinixDesktop::Runtime {
struct ElfInfo { QStringList needed; QString soname; QString error; };
ElfInfo elfInfo(const QString &path);
int loadedPlasmaAbi(QString *error = nullptr);
int installedPlasmaAbi(QString *error = nullptr, const QString &shell = {});
QString modulePath(const void *address);
}
