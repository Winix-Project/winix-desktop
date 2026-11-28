// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QJsonObject>
#include <QString>
namespace WinixDesktop::Runtime {
struct Bundle { QString adapter; QJsonObject manifest; QJsonObject selected; QString error; };
Bundle inspectBundle(const QString &plugin, int abi);
}
