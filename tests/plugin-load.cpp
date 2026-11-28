// SPDX-License-Identifier: GPL-2.0-or-later
#include <QApplication>
#include <QMenu>
#include <KPluginFactory>
#include <KPluginMetaData>
#include <plasma/containmentactions.h>
#include <cstdio>
#include "runtimeplatform.h"
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    if(argc!=2)return 2;
    const KPluginMetaData metadata(QString::fromLocal8Bit(argv[1]));
    auto result=KPluginFactory::instantiatePlugin<Plasma::ContainmentActions>(metadata,nullptr);
    if(!result) {std::fprintf(stderr,"%s\n",qPrintable(result.errorString));return 1;}
    if(WinixDesktop::Runtime::loadedPlasmaAbi()!=WINIX_DESKTOP_EXPECTED_ABI)return 8;
    if(metadata.pluginId()!=QLatin1String("org.winix.desktop.contextmenu"))return 3;
    if(!result.plugin->contextualActions().isEmpty())return 4;
    QObject *builder=nullptr;
    for(auto *child:result.plugin->children())
        if(QByteArray(child->metaObject()->className())=="WinixDesktop::MenuBuilder")builder=child;
    if(!builder)return 5;
    // Exercise owned QWidget destruction after the derived plugin members.
    // Former destruction callbacks accessed an already-destroyed QHash here.
    for(auto *widget:QApplication::allWidgets())if(auto *menu=qobject_cast<QMenu *>(widget)) {
        menu->setProperty("winixdesktop.owner",QVariant::fromValue(quintptr(builder)));
        menu->ensurePolished();
    }
    QMenu external;
    external.addAction("Lifetime regression");
    auto *originalStyle=external.style();
    external.setProperty("winixdesktop.owner",QVariant::fromValue(quintptr(builder)));
    external.ensurePolished();
    if(external.style()==originalStyle)return 6;
    delete result.plugin;
    if(external.style()!=originalStyle)return 7;
    std::puts("Independent packaged plugin loaded successfully.");
    return 0;
}
