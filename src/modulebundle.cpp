// SPDX-License-Identifier: GPL-2.0-or-later
#include "modulebundle.h"
#include "runtimeplatform.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonArray>

namespace WinixDesktop::Runtime {
Bundle inspectBundle(const QString &plugin, int abi)
{
    Bundle result;
    const QDir directory(QFileInfo(plugin).absolutePath() + QStringLiteral("/winixdesktop"));
    QFile file(directory.filePath(QStringLiteral("bundle.json")));
    if (!file.open(QIODevice::ReadOnly) || file.size() > 65536) {
        result.error = QStringLiteral("Missing Winix Desktop module manifest: ") + file.fileName(); return result;
    }
    result.manifest = QJsonDocument::fromJson(file.readAll()).object();
    if (result.manifest.value(QStringLiteral("schema")).toInt() != 1
        || result.manifest.value(QStringLiteral("version")).toString() != QLatin1String(WINIX_DESKTOP_VERSION)
        || result.manifest.value(QStringLiteral("source_id")).toString() != QLatin1String(WINIX_DESKTOP_SOURCE_ID)
        || result.manifest.value(QStringLiteral("core_abi")).toInt() != 1) {
        result.error = QStringLiteral("Incompatible or incomplete Winix Desktop module bundle."); return result;
    }
    for (const auto &value : result.manifest.value(QStringLiteral("adapters")).toArray()) {
        const auto object = value.toObject();
        if (object.value(QStringLiteral("plasma_abi")).toInt() == abi) {
            if (!result.selected.isEmpty()) {result.error = QStringLiteral("Duplicate Plasma adapter ABI."); return result;}
            result.selected = object;
        }
    }
    if (result.selected.isEmpty()) {
        result.error = QStringLiteral("This bundle has no adapter for Plasma library ABI %1.").arg(abi); return result;
    }
    const auto verified = [&](const QJsonObject &entry) -> QString {
        const auto relative = entry.value(QStringLiteral("file")).toString();
        if (relative.isEmpty() || QDir::isAbsolutePath(relative) || QDir::cleanPath(relative).startsWith(QLatin1String(".."))) return {};
        const auto absolute = QFileInfo(directory.filePath(relative)).canonicalFilePath();
        if (!absolute.startsWith(directory.canonicalPath() + QLatin1Char('/'))) return {};
        QFile payload(absolute);
        if (!payload.open(QIODevice::ReadOnly)) return {};
        QCryptographicHash hash(QCryptographicHash::Sha256);
        if (!hash.addData(&payload) || QString::fromLatin1(hash.result().toHex()) != entry.value(QStringLiteral("sha256")).toString()) return {};
        return absolute;
    };
    const auto core = verified(result.manifest.value(QStringLiteral("core")).toObject());
    result.adapter = verified(result.selected);
    if (core.isEmpty() || result.adapter.isEmpty()) {
        result.error = QStringLiteral("Winix Desktop core/adapter payload is missing or does not match its manifest."); return result;
    }
    const auto dependencies = elfInfo(result.adapter);
    if (!dependencies.error.isEmpty()
        || !dependencies.needed.contains(QStringLiteral("libPlasma.so.%1").arg(abi))
        || !dependencies.needed.contains(QStringLiteral("libPlasmaQuick.so.%1").arg(abi)))
        result.error = QStringLiteral("The selected adapter's ELF dependencies do not match the running Plasma ABI.");
    return result;
}
}
