// SPDX-License-Identifier: GPL-2.0-or-later
// Profiles/ordering adapted from Winix Explorer context-menu, 2026-11-22.
#include "itemmenus.h"
#include <KDesktopFile>
#include <KConfigGroup>
#include <KLocalizedString>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSet>
#include <QPointer>
#include <QWidgetAction>
#include <memory>
namespace WinixDesktop {
namespace {
QString comparableLabel(QString text) {
    return text.section(u'\t',0,0).remove(u'&').replace(QStringLiteral("..."),QStringLiteral("…")).trimmed().toCaseFolded();
}

bool itemMenu(const QString &surface) {
    static const QSet<QString> surfaces{"A2","A3","A4","A5","A6","A7","A12","B12","C4"};
    return surfaces.contains(surface);
}

bool excludedService(const QString &key) {
    return key==QLatin1String("activities") || key==QLatin1String("move to new folder") || key==QLatin1String("slideshow")
        || key==QLatin1String("copy to") || key==QLatin1String("move to")
        || key==QLatin1String("copy other view") || key==QLatin1String("move other view");
}

bool excludedShortcutCommand(const QString &key) {
    static const QSet<QString> excluded{"open with","copy","cut","duplicate","compress","movetotrash","delete","deletefile",
        "share","assign tags","copy path","shortcut properties"};
    return excluded.contains(key);
}

bool excludedItemAction(const QAction &action,const QString &surface,bool managedShortcuts) {
    if(!itemMenu(surface))return false;
    const auto key=commandKey(action);
    if(managedShortcuts && excludedShortcutCommand(key))return true;
    if(key==QLatin1String("copy to") || key==QLatin1String("move to")
        || key==QLatin1String("copy other view") || key==QLatin1String("move other view"))return true;
    if(!managedShortcuts) {
        if(surface==QLatin1String("A2") && (key==QLatin1String("start") || key==QLatin1String("empty trash") || key==QLatin1String("configure trash")))return true;
        if(surface==QLatin1String("A6") && key==QLatin1String("pin"))return true;
        if(surface==QLatin1String("A4") && (key==QLatin1String("give access to") || key==QLatin1String("start")))return true;
    }
    // Explorer suppresses these providers in addAdditionalActions, before the
    // JSON layout is applied. Plasma has already constructed its actions here.
    if(excludedService(key) || key==QLatin1String("new"))return true;
    // Explorer constructs Trash contents without any generic service providers.
    // A denylist would keep leaking unrelated providers (for example Vaults).
    if(surface==QLatin1String("A12")) {
        static const QSet<QString> allowed{"restore","copy","cut","delete","deletefile","copy path","properties"};
        return !allowed.contains(key);
    }
    if(surface==QLatin1String("B12") || surface==QLatin1String("C4")) {
        // Keep the dedicated virtual-location commands and real operations on
        // its desktop shortcut, rather than generic file-service providers.
        static const QSet<QString> shortcut{"open","open window","copy","cut","rename","movetotrash","deletefile","copy path","shortcut properties","properties"};
        if(managedShortcuts && key==QLatin1String("hide"))return false;
        if(shortcut.contains(key))return false;
        return surface==QLatin1String("B12")
            ? key!=QLatin1String("start") && key!=QLatin1String("open kde partition manager")
            : key!=QLatin1String("empty trash") && key!=QLatin1String("configure trash");
    }
    if(key==QLatin1String("paste"))
        return (surface!=QLatin1String("A3") && surface!=QLatin1String("A4")) || !action.isEnabled();
    if(key==QLatin1String("open terminal"))
        return surface==QLatin1String("A2") || surface==QLatin1String("A5") || surface==QLatin1String("A7") || surface==QLatin1String("A12");
    if(key==QLatin1String("shortcut"))return surface==QLatin1String("A4") || surface==QLatin1String("A12");
    return false;
}

void pruneServiceContainers(QMenu &menu,bool managedShortcuts) {
    // KDE can nest providers in Actions. Do not apply item-only exclusions to
    // application, template, tag, sharing or destination submenu commands.
    static const QSet<QString> owned{"open with","new","assign tags","compress","share","give access to","copy to","move to"};
    bool changed=false;
    for(auto *action:menu.actions()) {
        const auto key=commandKey(*action);
        if(excludedService(key) || (managedShortcuts && excludedShortcutCommand(key))) {menu.removeAction(action);changed=true;continue;}
        if(auto *child=action->menu();child && !owned.contains(key)) {
            const bool hadCommands=!child->isEmpty();
            pruneServiceContainers(*child,managedShortcuts);
            if(hadCommands && child->isEmpty()){menu.removeAction(action);changed=true;}
        }
    }
    if(changed) {
        QAction *separator=nullptr;
        bool command=false;
        for(auto *action:menu.actions()) {
            if(action->isSeparator()) {
                if(!command || separator)menu.removeAction(action);
                else separator=action;
            } else {command=true;separator=nullptr;}
        }
        if(separator)menu.removeAction(separator);
    }
}

class Labels final:public QObject {
public:
    explicit Labels(QObject *parent):QObject(parent){}
    struct State {QPointer<QAction> action;QString original,label;QMetaObject::Connection changed;bool updating=false;};
    QList<std::shared_ptr<State>> states;
    void set(QAction *action,const QString &label) {
        if(action->text()==label)return;
        auto state=std::make_shared<State>();state->action=action;state->original=action->text();state->label=label;
        state->changed=connect(action,&QAction::changed,this,[state]{
            if(!state->action || state->updating || state->action->text()==state->label)return;
            state->original=state->action->text();state->updating=true;state->action->setText(state->label);state->updating=false;
        });
        state->updating=true;action->setText(label);state->updating=false;states.append(state);
    }
    ~Labels() override {for(auto &state:states)disconnect(state->changed);for(auto &state:states)if(state->action)state->action->setText(state->original);}
};
const QJsonObject &rules() {
    static const auto value=[] {QFile file(QStringLiteral(":/winixdesktop/menus/windows-commands.json"));
        file.open(QIODevice::ReadOnly);return QJsonDocument::fromJson(file.readAll()).object();}();
    return value;
}
}
QString itemSurface(const KFileItemList &items) {
    if(items.isEmpty())return QStringLiteral("A1");
    bool directories=true,files=true;
    for(const auto &item:items) {
        if(item.url().scheme()==QLatin1String("trash"))return QStringLiteral("A12");
        directories &= item.isDir();files &= !item.isDir();
    }
    if(items.size()>1)return directories?QStringLiteral("A6"):files?QStringLiteral("A5"):QStringLiteral("A7");
    const auto &item=items.first();
    if(item.isDesktopFile() && managedDesktopShortcuts(items)) {
        KDesktopFile entry(item.localPath());
        if(entry.hasLinkType() && QUrl(entry.readUrl()).scheme()==QLatin1String("trash"))return QStringLiteral("C4");
        if(item.url().fileName()==QLatin1String("org.winix.Desktop.ThisPC.desktop")
            || entry.desktopGroup().readEntry("Exec",QString{}).contains(QStringLiteral("--open-this-pc")))return QStringLiteral("B12");
        if(entry.hasLinkType())return QStringLiteral("A4");
    }
    // Explorer treats ordinary .desktop entries (including Type=Link) as files.
    return item.isLink()?QStringLiteral("A4"):item.isDir()?QStringLiteral("A3"):QStringLiteral("A2");
}
bool managedDesktopShortcuts(const KFileItemList &items) {
    if(items.isEmpty())return false;
    static const QSet<QString> names{"org.winix.Desktop.ThisPC.desktop","org.winix.Desktop.Home.desktop",
        "org.winix.Desktop.Trash.desktop","org.winix.Desktop.Settings.desktop"};
    for(const auto &item:items)
        if(!item.isDesktopFile() || item.url().scheme()==QLatin1String("trash") || !names.contains(item.url().fileName()))return false;
    return true;
}
QString commandKey(const QAction &a) {
    const auto tag=a.property("winixdesktop.command").toString();
    if(!tag.isEmpty())return tag;
    const auto name=a.objectName();
    static const QHash<QString,QString> plasma{{"cut","cut"},{"copy","copy"},{"paste","paste"},{"pasteto","paste"},
        {"rename","rename"},{"remove","movetotrash"},{"trash","movetotrash"},{"del","deletefile"},
        {"restoreFromTrash","restore"},{"emptyTrash","empty trash"},{"showTarget","show target"},{"newMenu","new"},
        {"movetonewfolderitemaction","move to new folder"},{"slideshowfileitemaction","slideshow"},
        {"kactivitymanagerd_fileitem_linking_plugin","activities"}};
    if(plasma.contains(name))return plasma.value(name);
    const auto aliases=rules().value("aliases").toObject();
    if(aliases.contains(name))return aliases.value(name).toString();
    const QHash<QString,QString> localized{
        {comparableLabel(i18ndc("ark","@action:inmenu Compress submenu in Winix Explorer context menu","Compress")),QStringLiteral("compress")},
        {comparableLabel(i18ndc("kio5_admin","@action","Open as Administrator")),QStringLiteral("open as administrator")},
        {comparableLabel(i18nd("baloowidgets5","Assign Tags")),QStringLiteral("assign tags")},
        {comparableLabel(i18nd("purpose6_fileitemaction","Share")),QStringLiteral("share")},
        {comparableLabel(i18nd("kio6_activities","Activities")),QStringLiteral("activities")},
        {comparableLabel(i18ndc("dolphin","@action:inmenu","Move to New Folder")),QStringLiteral("move to new folder")},
        {comparableLabel(i18ndc("dolphin","@action:inmenu","Move to New Folder…")),QStringLiteral("move to new folder")},
        {comparableLabel(i18ndc("winixexplorer","@action:inmenu","Move to New Folder…")),QStringLiteral("move to new folder")},
        {comparableLabel(i18ndc("gwenview","@action:inmenu Start a slideshow Dolphin context menu","Start a Slideshow")),QStringLiteral("slideshow")},
        {comparableLabel(i18ndc("gwenview","@action:inmenu Start a slideshow Dolphin context menu","Start a Slideshow with selected images")),QStringLiteral("slideshow")}};
    const auto label=comparableLabel(a.text());
    if(localized.contains(label))return localized.value(label);
    if(label==QStringLiteral("move to new folder…"))return QStringLiteral("move to new folder");
    if(label==QLatin1String("start a slideshow") || label==QLatin1String("start a slideshow with selected images"))return QStringLiteral("slideshow");
    if(a.icon().name()==QLatin1String("activities"))return QStringLiteral("activities");
    if(a.data().metaType()==QMetaType::fromType<Qt::DropAction>()) {
        switch(a.data().value<Qt::DropAction>()) {
        case Qt::CopyAction:return QStringLiteral("copy here");
        case Qt::MoveAction:return QStringLiteral("move here");
        case Qt::LinkAction:return QStringLiteral("link here");
        default:break;
        }
    }
    if(aliases.contains(label))return aliases.value(label).toString();
    if(rules().value("commands").toObject().contains(label))return label;
    // Service commands can share an icon with a host command (Run In Konsole
    // uses utilities-terminal). Their native labels/identities remain distinct.
    if(name==QLatin1String("menuaction"))return label;
    if(a.icon().name()==QLatin1String("process-stop"))return QStringLiteral("cancel");
    return aliases.value(a.icon().name()).toString(label);
}
void arrangeItemMenu(QMenu &menu,const QString &surface,bool managedShortcuts) {
    if(menu.property("winixdesktop.arranged").toBool())return;
    menu.setProperty("winixdesktop.arranged",true);
    menu.setProperty("winixdesktop.surface",surface);
    if(itemMenu(surface))pruneServiceContainers(menu,managedShortcuts);
    auto profile=rules().value("profiles").toObject().value(rules().value("surfaces").toObject().value(surface).toString()).toArray();
    if(surface==QLatin1String("B12"))profile=QJsonArray{"open","open window","|","start","open kde partition manager","|","copy","cut","rename","movetotrash","deletefile","|","copy path","*","properties"};
    if(surface==QLatin1String("C4"))profile=QJsonArray{"open","open window","|","empty trash","configure trash","|","copy","cut","rename","movetotrash","deletefile","|","copy path","*","properties"};
    if(managedShortcuts)for(qsizetype i=0;i<profile.size();++i)
        if(profile.at(i).toString()==QLatin1String("deletefile"))profile[i]=QStringLiteral("hide");
    const auto original=menu.actions();
    auto *restore=new Labels(&menu);
    const auto labelSurface=(surface==QLatin1String("A5") || surface==QLatin1String("A7"))?QStringLiteral("A2"):surface;
    const auto labels=rules().value("labels").toObject().value(labelSurface).toObject();
    const auto definitions=rules().value("commands").toObject();
    QHash<QString,QList<QAction *>> lookup;
    for(auto *a:original)if(!a->isSeparator() && !excludedItemAction(*a,surface,managedShortcuts)) {
        auto key=commandKey(*a);
        if(surface==QLatin1String("A12") && (key==QLatin1String("movetotrash") || key==QLatin1String("deletefile")))key=QStringLiteral("delete");
        lookup[key].append(a);
    }
    QList<QAction *> ordered,extra,trailing;
    QSet<QAction *> used;
    bool separator=false,tail=false;
    auto *defaultAction=menu.defaultAction();
    QAction *newDefault=nullptr;
    const auto proxy=[&](QAction *source,const QString &key) {
        auto label=labels.value(key).toString(definitions.value(key).toString());
        if(key==QLatin1String("open tab") || key==QLatin1String("open window") || key==QLatin1String("open tabs") || key==QLatin1String("open split view"))label=source->text();
        if(surface==QLatin1String("F1") && (key==QLatin1String("copy here") || key==QLatin1String("move here")
            || key==QLatin1String("create shortcuts here") || key==QLatin1String("link here")))label=source->text();
        if(key==QLatin1String("duplicate"))label=i18nd("winixdesktop","Duplicate Here");
        if(key==QLatin1String("hide"))label=i18nd("winixdesktop","Hide");
        if(key==QLatin1String("movetotrash"))label=i18nd("winixdesktop","Move to Recycle Bin");
        if(key==QLatin1String("deletefile") || (surface==QLatin1String("A12") && key==QLatin1String("delete")))label=i18nd("winixdesktop","Delete Permanently");
        if(label.isEmpty())label=source->text();
        else label=i18ndc("winixdesktop","Menu command",label.toUtf8().constData());
        restore->set(source,label);
        if(source==defaultAction)newDefault=source;
        return source;
    };
    for(const auto entry:profile) {
        const auto key=entry.toString();
        auto &block=tail?trailing:ordered;
        if(key==QLatin1String("*")){tail=true;separator=false;continue;}
        if(key==QLatin1String("|")){separator=!block.isEmpty();continue;}
        for(auto *source:lookup.value(key))if(!used.contains(source)) {
            if(separator){auto *line=new QAction(&menu);line->setSeparator(true);block.append(line);separator=false;}
            block.append(proxy(source,key));used.insert(source);
        }
    }
    // Retain unknown providers, but never reintroduce Explorer's exclusions in
    // the wildcard group just because the copied JSON has no position for them.
    for(auto *a:original)if(!a->isSeparator() && !used.contains(a) && !excludedItemAction(*a,surface,managedShortcuts))extra.append(proxy(a,commandKey(*a)));
    const auto join=[&](const QList<QAction *> &block){if(block.isEmpty())return;
        if(!ordered.isEmpty()){auto *line=new QAction(&menu);line->setSeparator(true);ordered.append(line);}ordered.append(block);};
    join(extra);join(trailing);
    // A provider's QWidgetAction can own a one-shot editor/button group.
    // Removing/reinserting it asks Qt to destroy and recreate that widget; some
    // native KIO providers cannot recreate it. Keep retained widgets attached
    // in their native relative order and move ordinary actions around them.
    QList<QAction *> fixedWidgets;
    for(auto *a:original)if(ordered.contains(a) && qobject_cast<QWidgetAction *>(a))fixedWidgets.append(a);
    qsizetype widgetIndex=0;
    for(auto *&a:ordered)if(qobject_cast<QWidgetAction *>(a))a=fixedWidgets.at(widgetIndex++);
    // Never empty a visible drop menu: that cancels its native DropJob.
    auto *anchor=new QAction(&menu);anchor->setSeparator(true);
    menu.insertAction(menu.actions().value(0),anchor);
    QAction *before=nullptr;
    for(auto it=ordered.crbegin();it!=ordered.crend();++it) {
        auto *a=*it;
        if(!qobject_cast<QWidgetAction *>(a))menu.insertAction(before,a);
        before=a;
    }
    for(auto *a:original)if(!ordered.contains(a))menu.removeAction(a);
    menu.removeAction(anchor);delete anchor;
    if(newDefault)menu.setDefaultAction(newDefault);
}
}
