// SPDX-License-Identifier: GPL-2.0-or-later
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibraryInfo>
#include <QPluginLoader>
#include <QStandardPaths>
#include <KPluginFactory>
#include <KPluginMetaData>
#include "runtimeplatform.h"
#include "modulebundle.h"
#include <QLibrary>
#include <cstdio>

int main(int argc, char **argv)
{
    // A separate offscreen process probes the plugin without touching the live shell.
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("winix-desktop-runtime"));
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({QStringLiteral("check"), QStringLiteral("Report runtime compatibility as JSON")});
    parser.addOption({QStringLiteral("plugin-file"), QStringLiteral("Probe this plugin file"), QStringLiteral("path")});
    parser.process(app);
    const QString id = QStringLiteral("org.winix.desktop.contextmenu");
    QStringList paths{QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                      + QStringLiteral("/winixdesktop/plugins")};
    paths += QCoreApplication::libraryPaths();
    paths += QLibraryInfo::path(QLibraryInfo::PluginsPath);
    paths += QStringLiteral(WINIX_DESKTOP_PLUGIN_DIR);
    paths.removeAll(QString{});
    paths.removeDuplicates();
    QStringList candidates;
    if (parser.isSet(QStringLiteral("plugin-file"))) {
        candidates << QFileInfo(parser.value(QStringLiteral("plugin-file"))).absoluteFilePath();
    } else {
        for (const auto &path : paths) {
            const auto file = QDir(path).filePath(QStringLiteral("plasma/containmentactions/") + id + QStringLiteral(".so"));
            if (QFileInfo::exists(file) && !candidates.contains(file)) candidates << file;
        }
    }
    QJsonObject report{{QStringLiteral("schema"), 1},
                       {QStringLiteral("qt_version"), QString::fromLatin1(qVersion())},
                       {QStringLiteral("version"), QStringLiteral(WINIX_DESKTOP_VERSION)},
                       {QStringLiteral("plugin_paths"), QJsonArray::fromStringList(paths)},
                       {QStringLiteral("candidates"), QJsonArray::fromStringList(candidates)},
                       {QStringLiteral("loadable"), false}};
    if (candidates.isEmpty()) {
        report.insert(QStringLiteral("error"), QStringLiteral("Winix Desktop plugin was not found in the Qt plugin paths."));
    } else {
        // Do not hide an incompatible user-local plugin behind a working system copy.
        const auto file = candidates.first();
        report.insert(QStringLiteral("plugin"), file);
        const KPluginMetaData metadata(file);
        report.insert(QStringLiteral("plugin_version"), metadata.version());
        if (metadata.pluginId() != id || metadata.version() != QLatin1String(WINIX_DESKTOP_VERSION)) {
            report.insert(QStringLiteral("error"), QStringLiteral("Invalid Winix Desktop plugin metadata: ") + file);
        } else {
            QString error;
            const auto entryElf = WinixDesktop::Runtime::elfInfo(file);
            error = entryElf.error;
            for (const auto &dependency : entryElf.needed)
                if (dependency.startsWith(QLatin1String("libPlasma.so.")) || dependency.startsWith(QLatin1String("libPlasmaQuick.so.")))
                    error = QStringLiteral("Replace the legacy single-ABI plugin with the complete universal bundle.");
            const int abi = error.isEmpty() ? WinixDesktop::Runtime::installedPlasmaAbi(&error) : 0;
            report.insert(QStringLiteral("plasma_abi"), abi);
            const auto bundle = WinixDesktop::Runtime::inspectBundle(file, abi);
            if (error.isEmpty()) error = bundle.error;
            report.insert(QStringLiteral("adapter"), bundle.adapter);
            report.insert(QStringLiteral("libplasma_build_version"), bundle.selected.value(QStringLiteral("plasma_build_version")));
            QLibrary plasma(QStringLiteral("Plasma"), abi);
            plasma.setLoadHints(QLibrary::ResolveAllSymbolsHint | QLibrary::PreventUnloadHint);
            if (error.isEmpty() && !plasma.load()) error = plasma.errorString();
            if (!error.isEmpty()) {
                report.insert(QStringLiteral("error"), error);
            } else {
            QPluginLoader loader(file);
            loader.setLoadHints(QLibrary::ResolveAllSymbolsHint | QLibrary::PreventUnloadHint);
            if (!loader.load()) {
                report.insert(QStringLiteral("error"), loader.errorString());
            } else {
                auto *factory = qobject_cast<KPluginFactory *>(loader.instance());
                auto *object = factory ? factory->create<QObject>() : nullptr;
                const int loadedAbi = WinixDesktop::Runtime::loadedPlasmaAbi();
                report.insert(QStringLiteral("loaded_plasma_abi"), loadedAbi);
                if (object && object->inherits("Plasma::ContainmentActions") && loadedAbi == abi) {
                    report.insert(QStringLiteral("loadable"), true);
                } else {
                    report.insert(QStringLiteral("error"), QStringLiteral("The selected native adapter could not create its containment actions."));
                }
                delete object;
            }
            }
        }
    }
    const auto json = QJsonDocument(report).toJson(QJsonDocument::Indented);
    std::fwrite(json.constData(), 1, size_t(json.size()), stdout);
    return report.value(QStringLiteral("loadable")).toBool() ? 0 : 1;
}
