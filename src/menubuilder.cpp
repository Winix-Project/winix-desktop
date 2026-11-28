// SPDX-License-Identifier: GPL-2.0-or-later
#include "menubuilder.h"
#include <KDesktopFile>
#include "officetemplates.h"
#include "menuicons.h"
#include <QActionGroup>
#include <KLocalizedString>
#include <QJsonArray>
#include <QJsonObject>
#include <QSet>
namespace WinixDesktop {
namespace {
QString text(const char *s) { return i18nd("winixdesktop", s); }
void mark(QAction &action, const char *id) {
    action.setObjectName(QString::fromLatin1(id));
    action.setProperty("winixdesktop.action", true);
}
}
MenuBuilder::MenuBuilder(QObject *parent) : QObject(parent) {
    const QList<QPair<QAction *, const char *>> actions{
        {&m_viewAction,"view"},{&m_sort,"sort"},{&m_refresh,"refresh"},{&m_paste,"paste"},
        {&m_undo,"undo"},{&m_terminal,"terminal"},{&m_create,"new"},{&m_display,"display"},
        {&m_personalise,"personalise"},{&m_edit,"edit"}};
    for (const auto &[a,id] : actions) {
        mark(*a,id);
        a->setProperty("winixdesktop.owner",QVariant::fromValue(quintptr(this)));
    }
    m_viewAction.setMenu(&m_view);
    m_create.setMenu(&m_new);
    m_display.setIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-display")));
    m_personalise.setIcon(QIcon::fromTheme(QStringLiteral("preferences-desktop-wallpaper")));
    m_display.setProperty("winixdesktop.showIcon", true);
    m_personalise.setProperty("winixdesktop.showIcon", true);
    for (int i=0; i<4; ++i) { auto *a=new QAction(this); a->setSeparator(true); m_separators.append(a); }
    connect(&m_terminal,&QAction::triggered,this,[this]{ Q_EMIT openTerminal(m_directory); });
    connect(&m_display,&QAction::triggered,this,&MenuBuilder::displaySettings);
}
void MenuBuilder::bind(QAction &proxy, QAction *native, const QString &label) {
    for (const auto &c : proxy.property("winixdesktop.connections").value<QList<QMetaObject::Connection>>()) disconnect(c);
    QList<QMetaObject::Connection> connections;
    proxy.setText(label);
    proxy.setEnabled(native && native->isEnabled());
    proxy.setCheckable(native && native->isCheckable());
    proxy.setChecked(native && native->isChecked());
    if (native) {
        const QPointer<QAction> target(native);
        const QPointer<QAction> presented(&proxy);
        const auto sync=[presented,target] {
            if(!presented)return;
            presented->setEnabled(target && target->isEnabled());
            presented->setCheckable(target && target->isCheckable());
            presented->setChecked(target && target->isChecked());
        };
        connections << connect(native,&QAction::changed,&proxy,sync);
        connections << connect(native,&QObject::destroyed,&proxy,[&proxy]{ proxy.setEnabled(false); });
        connections << connect(&proxy,&QAction::triggered,native,[target,sync]{ if(target && target->isEnabled()) target->trigger();sync(); });
    }
    proxy.setProperty("winixdesktop.connections",QVariant::fromValue(connections));
}
QAction *MenuBuilder::shared(QMenu &menu, QAction *native) {
    auto *proxy = new QAction(&menu);
    bind(*proxy,native,native->text().section(u'\t',0,0));
    proxy->setMenu(native->menu());
    proxy->setData(native->data());
    proxy->setIcon(native->icon());
    proxy->setProperty("winixdesktop.nativeIconName",native->icon().name());
    proxy->setProperty("winixdesktop.radio",native->actionGroup() && native->actionGroup()->isExclusive());
    proxy->setVisible(native->isVisible());
    menu.addAction(proxy);
    return proxy;
}
void MenuBuilder::buildView(QAction *native, QAction *showDesktopIcons) {
    m_view.clear();
    m_sort.setMenu(nullptr);
    m_sort.setEnabled(false);
    if (!native || !native->menu()) return;
    QList<QMenu *> sections;
    QList<QAction *> toggles;
    // Plasma 6.3 defines Sort, Icon Size, Arrange, Align, then the two
    // switches. Preserve its action objects and discover Sort by its sentinel.
    for (auto *a : native->menu()->actions()) {
        if (auto *sub=a->menu(); sub && !sub->actions().isEmpty()
            && sub->actions().first()->isCheckable() && sub->actions().first()->data().isValid()
            && sub->actions().first()->data().toInt() == -1) {
            m_sort.setMenu(sub);
            m_sort.setEnabled(a->isEnabled());
        } else if(a->menu()) sections.append(a->menu());
        else if(!a->isSeparator()) toggles.append(a);
    }
    auto byData=[](QMenu *menu,int value)->QAction * {
        if(menu)for(auto *a:menu->actions())if(a->isCheckable() && a->data().isValid() && a->data().toInt()==value)return a;
        return nullptr;
    };
    auto *sizes=sections.value(0);
    auto *arrange=sections.value(1);
    auto *alignment=sections.value(2);
    if(sizes)for(auto *a:sizes->actions())if(!a->isSeparator()) {
        auto *proxy=shared(m_view,a);
        proxy->setObjectName(QStringLiteral("view.size.%1").arg(a->data().toInt()));
    }
    if(sizes)m_view.addSeparator();
    // Each entry forwards exactly one native action. Arrangement chooses
    // row/column flow; alignment independently chooses the starting edge.
    if(auto *horizontal=byData(arrange,0)) {
        auto *a=shared(m_view,horizontal);
        a->setText(text("Arrange Left to Right"));
        a->setObjectName(QStringLiteral("view.arrange.horizontal"));
    }
    if(auto *vertical=byData(arrange,1)) {
        auto *a=shared(m_view,vertical);
        a->setText(text("Arrange Top to Bottom"));
        a->setObjectName(QStringLiteral("view.arrange.vertical"));
    }
    auto *left=byData(alignment,0);
    auto *right=byData(alignment,1);
    m_view.addSeparator();
    if(left) {auto *a=shared(m_view,left);a->setText(text("Align Left"));a->setObjectName(QStringLiteral("view.align.left"));}
    if(right) {auto *a=shared(m_view,right);a->setText(text("Align Right"));a->setObjectName(QStringLiteral("view.align.right"));}
    m_view.addSeparator();
    for(int i=0;i<toggles.size();++i) {
        auto *source=toggles[i];
        const bool locked=source->icon().name()==QLatin1String("lock") || (source->icon().name()!=QLatin1String("view-preview") && i==toggles.size()-1);
        auto *proxy=shared(m_view,source);
        proxy->setText(locked?text("Locked"):text("Show previews"));
        proxy->setObjectName(locked?QStringLiteral("view.locked"):QStringLiteral("view.previews"));
    }
    if(showDesktopIcons) {
        auto *proxy=shared(m_view,showDesktopIcons);
        proxy->setText(text("Show Desktop Icons"));
        proxy->setObjectName(QStringLiteral("view.icons"));
    }
}
void MenuBuilder::buildNew(QAction *native, const QUrl &directory) {
    m_new.clear();
    if (!native || !native->menu()) return;
    QList<QAction *> extra;
    QAction *folder=nullptr,*plain=nullptr;
    const auto comparable=[](QString label){return label.remove(u'&').replace(QStringLiteral("..."),QStringLiteral("…")).trimmed().toCaseFolded();};
    const auto htmlLabel=comparable(KDesktopFile(QStringLiteral(":/kio5/newfile-templates/HTMLFile.desktop")).readName());
    for (auto *a : native->menu()->actions()) {
        if(a->isSeparator()) continue;
        const auto icon=a->icon().name();
        if(icon==QLatin1String("folder")) folder=a;
        else if(icon==QLatin1String("text-plain")) plain=a;
        else if(comparable(a->text())==htmlLabel || comparable(a->text())==QStringLiteral("html file…") || icon.startsWith(QLatin1String("libreoffice-oasis-"))) continue;
        else extra.append(a);
    }
    if(folder) shared(m_new,folder)->setText(text("Folder"));
    m_new.addSeparator();
    if(plain) shared(m_new,plain)->setText(text("Text Document"));
    addOfficeTemplates(m_new,directory,createTemplate ? std::function<void(const QString &,const QString &)>([this,directory](const QString &extension,const QString &name){createTemplate(directory,extension,name);}) : std::function<void(const QString &,const QString &)>{});
    for(auto *a : extra) shared(m_new,a);
    for(auto *a:m_new.actions())if(!a->isSeparator()) {
        const auto name=a->property("winixdesktop.nativeIconName").toString();
        // Native theme engines choose the actual 16-pixel artwork, which can
        // differ from the bundled scalable fallback used by desktop icons.
        if(a->icon().isNull() && !name.isEmpty())a->setIcon(newItemIcon(name));
        if(a->icon().isNull())a->setIcon(newItemIcon(QStringLiteral("text-x-generic")));
        a->setProperty("winixdesktop.showIcon",true);
    }
}
QList<QAction *> MenuBuilder::build(const NativeActions &native) {
    m_directory=native.directory;
    m_viewAction.setText(text("View")); m_sort.setText(text("Sort by"));
    bind(m_refresh,native.refresh,text("Refresh")); m_terminal.setText(text("Open in Terminal"));
    m_create.setText(text("New")); m_display.setText(text("Display settings"));
    bind(m_paste,native.paste,text("Paste")); bind(m_undo,native.undo,text("Undo"));
    bind(m_personalise,native.personalise,text("Personalise"));
    if(native.personalise && !native.personalise->icon().isNull()) m_personalise.setIcon(native.personalise->icon());
    bind(m_edit,native.edit,text("Enter Edit mode"));
    buildView(native.view,native.showDesktopIcons);
    buildNew(native.create,native.directory);
    m_viewAction.setEnabled(native.view && native.view->isEnabled());
    m_create.setEnabled(native.create && native.create->isEnabled());
    m_terminal.setEnabled(native.terminalAllowed && native.directory.isLocalFile());
    m_display.setEnabled(native.displayAllowed);
    return {&m_viewAction,&m_sort,&m_refresh,m_separators[0],&m_paste,&m_undo,&m_terminal,
        m_separators[1],&m_create,m_separators[2],&m_display,&m_personalise,m_separators[3],&m_edit};
}
QAction *MenuBuilder::action(const QString &id) const {
    for(auto *a : {&m_viewAction,&m_sort,&m_refresh,&m_paste,&m_undo,&m_terminal,&m_create,&m_display,&m_personalise,&m_edit})
        if(a->objectName()==id) return const_cast<QAction *>(a);
    for(auto *a:m_view.actions())if(a->objectName()==id)return a;
    return nullptr;
}
QJsonArray MenuBuilder::inventory(const QList<QAction *> &actions) {
    QJsonArray rows;
    for(auto *a:actions) {
        QJsonObject row{{"id",a->objectName()},{"text",a->text()},{"enabled",a->isEnabled()},{"visible",a->isVisible()},
            {"separator",a->isSeparator()},{"checked",a->isChecked()},
            {"data",QJsonValue::fromVariant(a->data())},
            {"hasIcon",!a->icon().isNull()},{"iconName",a->icon().name()},
            {"showIcon",a->property("winixdesktop.showIcon").toBool()}};
        if(a->menu()) row.insert("children",inventory(a->menu()->actions()));
        rows.append(row);
    }
    return rows;
}
}
