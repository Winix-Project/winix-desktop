// SPDX-License-Identifier: GPL-2.0-or-later
#include "runtimeplatform.h"
#include "modulebundle.h"
#include <KPluginFactory>
#include <QPluginLoader>
#include <QDebug>
#include <memory>

// This entry point deliberately links only Qt Core and CoreAddons. In particular,
// it must never introduce a second Plasma/PlasmaQuick ABI into the shell process.
class WinixDesktopFactory final : public KPluginFactory {
    Q_OBJECT
    Q_INTERFACES(KPluginFactory)
    Q_PLUGIN_METADATA(IID KPluginFactory_iid FILE "metadata.json")
protected:
    QObject *create(const char *interface, QWidget *, QObject *parent, const QVariantList &args) override
    {
        if (qstrcmp(interface, "Plasma::ContainmentActions") && qstrcmp(interface, "QObject")) return nullptr;
        if (!m_factory) {
            QString error;
            const int abi = WinixDesktop::Runtime::loadedPlasmaAbi(&error);
            if (!abi) {qWarning() << "Winix Desktop:" << (error.isEmpty() ? QStringLiteral("The host has not loaded a Plasma library.") : error); return nullptr;}
            const auto bundle = WinixDesktop::Runtime::inspectBundle(
                WinixDesktop::Runtime::modulePath(reinterpret_cast<const void *>(&entryAddress)), abi);
            if (!bundle.error.isEmpty()) {qWarning() << "Winix Desktop:" << bundle.error; return nullptr;}
            m_loader = std::make_unique<QPluginLoader>(bundle.adapter);
            m_loader->setLoadHints(QLibrary::ResolveAllSymbolsHint | QLibrary::PreventUnloadHint);
            m_factory = qobject_cast<KPluginFactory *>(m_loader->instance());
            if (!m_factory) {qWarning() << "Winix Desktop adapter:" << m_loader->errorString(); return nullptr;}
        }
        auto *object = m_factory->create<QObject>(parent, args);
        if (object && !object->inherits("Plasma::ContainmentActions")) {delete object; return nullptr;}
        return object;
    }
private:
    static void entryAddress() {}
    std::unique_ptr<QPluginLoader> m_loader;
    KPluginFactory *m_factory = nullptr;
};
#include "pluginloader.moc"
