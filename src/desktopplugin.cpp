// SPDX-License-Identifier: GPL-2.0-or-later
#include "desktopplugin.h"
#include "folderviewbridge.h"
#include <QDir>
#include <QEventLoop>
#include "desktopinputitem.h"
#include "experiencepreferences.h"
#include <KAuthorized>
#include <KConfigGroup>
#include <KPluginFactory>
#include <KService>
#include <KSharedConfig>
#include <KConfigPropertyMap>
#include <PlasmaQuick/AppletQuickItem>
#include <QQmlProperty>
#include <QQuickWindow>
#include <KTerminalLauncherJob>
#include <KIO/ApplicationLauncherJob>
#include <plasma/containment.h>
#include <plasma/corona.h>
#include <QApplication>
#include <QEvent>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QWindow>
#include <QClipboard>
#include <QDialog>
#include <QLineEdit>
#include <QInputDialog>
#include <QSet>
#include <QTimer>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QLabel>
#include <QAbstractItemView>
#include <QAbstractItemModel>
#include <QKeyEvent>
#include <QFileInfo>
#include <QQmlExpression>
#include "itemmenus.h"
#include <KDirNotify>
#include <KDirWatch>
#include <KPropertiesDialog>
#include <KLocalizedString>
#include <KIO/FileUndoManager>
#ifdef WINIX_DESKTOP_DIAGNOSTICS
#include <QDropEvent>
#include <KIO/DropJob>
#include <KJobWindows>
#include <QDBusConnection>
#include <KDirLister>
#include <KDirModel>
#include <KFileItem>
#include <QAbstractProxyModel>
#include <QFileSystemWatcher>
#include <QQuickTextDocument>
#include <QTextBlock>
#include <QTextLayout>
#endif

K_PLUGIN_CLASS_WITH_JSON(WinixDesktop::DesktopPlugin,"metadata.json")
namespace WinixDesktop {
DesktopPlugin::DesktopPlugin(QObject *parent,const QVariantList &args)
    : Plasma::ContainmentActions(parent,args),m_builder(this) {
    qApp->installEventFilter(this);
    m_trashProperties.setText(i18nd("winixdesktop","Properties"));
    m_trashSeparator1.setSeparator(true);m_trashSeparator2.setSeparator(true);
    connect(&m_trashProperties,&QAction::triggered,this,[]{auto *dialog=new KPropertiesDialog(QUrl(QStringLiteral("trash:/")));dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->show();});
    m_builder.createTemplate=[this](const QUrl &url,const QString &extension,const QString &name){m_experience.createTemplate(url,extension,name);};
    connect(&m_experience,&DesktopExperience::menuReady,this,[this](QMenu *menu){m_rootMenu=menu;prepare(*menu);});
    m_showIcons.setCheckable(true);
    m_showIcons.setEnabled(false);
    connect(&m_showIcons,&QAction::triggered,this,[this](bool visible) {
        if(!applyIconVisibility(visible)) {m_showIcons.setChecked(m_iconsVisible);return;}
        m_iconsVisible=visible;
        auto config=KSharedConfig::openConfig(QStringLiteral("winixdesktoprc"));
        config->group(QStringLiteral("DesktopIcons")).group(QString::number(containment()->id())).writeEntry("Visible",visible);
        config->sync();
    });
    m_iconsRetry.setInterval(100);
    connect(&m_iconsRetry,&QTimer::timeout,this,[this] {
        const bool sizeReady=applyInitialIconSize();
        const bool visibilityReady=applyIconVisibility(m_iconsVisible);
        const bool experienceReady=m_experience.attach(desktopFolderView());
        if((sizeReady && visibilityReady && experienceReady) || ++m_visibilityAttempts>=50)m_iconsRetry.stop();
    });
    m_layoutRetry.setInterval(100);
    connect(&m_layoutRetry,&QTimer::timeout,this,[this] {
        if(applyInitialIconLayout() || ++m_layoutAttempts>=300)m_layoutRetry.stop();
    });
    m_layoutWatcher=KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("winixdesktoprc")));
    connect(m_layoutWatcher.data(),&KConfigWatcher::configChanged,this,[this](const KConfigGroup &group) {
        if(group.name()==QLatin1String("DesktopLayout"))checkInitialIconLayout();
    });
    // KDirWatch also observes creation of a missing file and atomic replacements.
    // The native desktop notifier can miss the first trashrc creation on a new profile.
    auto *trashWatch=new KDirWatch(this);
    trashWatch->addFile(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+QStringLiteral("/trashrc"));
    connect(trashWatch,&KDirWatch::dirty,this,&DesktopPlugin::refreshTrashIcon);
    connect(trashWatch,&KDirWatch::created,this,&DesktopPlugin::refreshTrashIcon);
    connect(&m_builder,&MenuBuilder::openTerminal,this,[](const QUrl &directory) {
        if(!KAuthorized::authorizeAction(QStringLiteral("shell_access")) || !directory.isLocalFile()) return;
        auto *job=new KTerminalLauncherJob(QString{});
        job->setWorkingDirectory(directory.toLocalFile());
        job->start();
    });
    connect(&m_builder,&MenuBuilder::displaySettings,this,[] {
        if(!KAuthorized::authorizeControlModule(QStringLiteral("kcm_kscreen.desktop"))) return;
        if(auto service=KService::serviceByDesktopName(QStringLiteral("kcm_kscreen"))) {
            auto *job=new KIO::ApplicationLauncherJob(service); job->start();
        }
    });
#ifdef WINIX_DESKTOP_DIAGNOSTICS
    if(qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS")) {
        QDBusConnection::sessionBus().registerObject(QStringLiteral("/WinixDesktop"),this,QDBusConnection::ExportAllInvokables);
    }
#endif
}
DesktopPlugin::~DesktopPlugin() {
    qApp->removeEventFilter(this);
    m_iconsRetry.stop();
    m_layoutRetry.stop();
    disconnect(m_readyConnection);
    delete m_hiddenInput.data();
    if(m_iconsView)m_iconsView->setVisible(true);
    for(const auto &state:std::as_const(m_menus)) if(state.menu) {
        // QWidget members die after m_menus. Disconnect their destruction
        // callbacks now, before any derived member storage is released.
        disconnect(state.menu,nullptr,this,nullptr);
        state.menu->setStyle(state.localStyle?state.style.data():nullptr);
        state.menu->setFont(state.localFont?state.font:QFont{});
        state.menu->setAttribute(Qt::WA_TranslucentBackground,state.translucent);
        state.menu->setToolTipsVisible(state.toolTipsVisible);
        state.menu->setProperty("winixdesktop.styled",{});
        state.menu->setProperty("winixdesktop.owner",{});
    }
    m_menus.clear();
#ifdef WINIX_DESKTOP_DIAGNOSTICS
    if(qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS"))
        QDBusConnection::sessionBus().unregisterObject(QStringLiteral("/WinixDesktop"));
#endif
}
void DesktopPlugin::restore(const KConfigGroup &) {
    auto *desktop=containment();
    if(!desktop)return;
    m_iconsVisible=KSharedConfig::openConfig(QStringLiteral("winixdesktoprc"))->group(QStringLiteral("DesktopIcons"))
        .group(QString::number(desktop->id())).readEntry("Visible",true);
    m_showIcons.setChecked(m_iconsVisible);
    disconnect(m_readyConnection);
    m_readyConnection=connect(desktop,&Plasma::Containment::uiReadyChanged,this,[this](bool ready) {
        if(ready) {m_visibilityAttempts=0;m_iconsRetry.start();}
    });
    m_visibilityAttempts=0;
    m_iconsRetry.start();
    checkInitialIconLayout();
}
void DesktopPlugin::checkInitialIconLayout() {
    const auto group=m_layoutWatcher->config()->group(QStringLiteral("DesktopLayout"));
    const auto request=group.readEntry("Request",QString{});
    if(request.isEmpty() || request==group.readEntry("AppliedRequest",QString{})) {m_layoutRetry.stop();return;}
    if(request!=m_layoutRequest) {m_layoutRequest=request;m_layoutPrimed=false;}
    m_layoutAttempts=0;
    m_layoutRetry.start();
}
bool DesktopPlugin::applyInitialIconLayout() {
    auto *desktop=containment();
    auto *view=desktopFolderView();
    if(!desktop || !view)return false;
    const auto config=m_layoutWatcher->config();
    auto request=config->group(QStringLiteral("DesktopLayout"));
    if(request.readEntry("Request",QString{})!=m_layoutRequest)return true;
    const QUrl directory(request.readEntry("Directory",QString{}));
    const auto shown=desktop->config().group(QStringLiteral("General")).readEntry("url",QUrl(QStringLiteral("desktop:/")));
    const bool standardDesktop=shown.scheme()==QLatin1String("desktop") && (shown.path().isEmpty() || shown.path()==QLatin1String("/"));
    if(!directory.isLocalFile() || (!standardDesktop
        && shown.adjusted(QUrl::StripTrailingSlash)!=directory.adjusted(QUrl::StripTrailingSlash)))return false;
    auto *model=qobject_cast<QAbstractItemModel *>(desktopFolderModel());
    if(!model)return false;
    const auto names=QStringList{QStringLiteral("org.winix.Desktop.ThisPC.desktop"),QStringLiteral("org.winix.Desktop.Home.desktop"),
        QStringLiteral("org.winix.Desktop.Trash.desktop"),QStringLiteral("org.winix.Desktop.Settings.desktop")};
    const int role=model->roleNames().key("url",-1);
    if(role<0)return false;
    QStringList expected;
    for(const auto &name:names) {
        if(!QFileInfo::exists(directory.toLocalFile()+QLatin1Char('/')+name))continue;
        bool found=false;
        for(int row=0;row<model->rowCount();++row)
            if(model->data(model->index(row,0),role).toUrl().fileName()==name) {found=true;break;}
        if(!found)return false; // Wait until Folder View has listed each visible shortcut.
        expected.append(name);
    }
    if(expected.isEmpty())return false;
    if(!m_layoutPrimed) {
        auto *settings=desktop->configuration();
        for(const auto *key:{"arrangement","alignment","sortMode"})if(settings->isImmutable(QLatin1String(key)))return false;
        if(!QQmlProperty::write(settings,QStringLiteral("arrangement"),1)
            || !QQmlProperty::write(settings,QStringLiteral("alignment"),0)
            || !QQmlProperty::write(settings,QStringLiteral("sortMode"),-1))return false;
        settings->writeConfig();
        m_layoutPrimed=true;
        return false; // Let native QML update flow and grid dimensions before moving.
    }
    auto *grid=view->property("view").value<QObject *>();
    auto *positioner=grid?qobject_cast<QAbstractItemModel *>(grid->property("model").value<QObject *>()):nullptr;
    if(!positioner || !positioner->property("enabled").toBool()
        || positioner->property("perStripe").toInt()<expected.size())return false;
    const int urlRole=positioner->roleNames().key("url",-1);
    if(urlRole<0)return false;
    QHash<QString,int> sourceSlots;
    QSet<int> occupied;
    for(int row=0;row<positioner->rowCount();++row) {
        const auto url=positioner->data(positioner->index(row,0),urlRole).toUrl();
        if(url.isEmpty())continue;
        occupied.insert(row);
        if(expected.contains(url.fileName()))sourceSlots.insert(url.fileName(),row);
    }
    if(sourceSlots.size()!=expected.size())return false;
    QVariantList moves;
    QSet<int> sources;
    for(int target=0;target<expected.size();++target) {
        const int source=sourceSlots.value(expected[target]);
        sources.insert(source);
        moves.append(source);moves.append(target);
    }
    // Reserve the first column without overlapping or dropping unrelated files.
    int free=expected.size();
    for(int slot=0;slot<expected.size();++slot)if(occupied.contains(slot) && !sources.contains(slot)) {
        while(occupied.contains(free))++free;
        moves.append(slot);moves.append(free);occupied.insert(free++);
    }
    int moved=-1;
    if(!QMetaObject::invokeMethod(positioner,"move",Qt::DirectConnection,Q_RETURN_ARG(int,moved),Q_ARG(QVariantList,moves)))return false;
    for(int target=0;target<expected.size();++target)
        if(positioner->data(positioner->index(target,0),urlRole).toUrl().fileName()!=expected[target])return false;
    QMetaObject::invokeMethod(model,"clearSelection",Qt::DirectConnection);
    request.writeEntry("AppliedRequest",m_layoutRequest);
    config->sync();
    return true;
}
QQuickItem *DesktopPlugin::desktopFolderView() {
    return FolderViewBridge::view(containment());
}
bool DesktopPlugin::applyInitialIconSize() {
    auto *desktop=containment();
    if(!desktop)return false;
    auto config=KSharedConfig::openConfig(QStringLiteral("winixdesktoprc"));
    auto group=config->group(QStringLiteral("DesktopIcons")).group(QString::number(desktop->id()));
    if(group.readEntry("InitialSizeApplied",false))return true;
    if(!desktopFolderView())return false;
    auto *settings=desktop->configuration();
    // Plasma 6.3's native size index 2 is Small. Apply the installation
    // default once per desktop so later menu choices survive reactivation.
    if(settings->isImmutable(QStringLiteral("iconSize"))
        || !QQmlProperty::write(settings,QStringLiteral("iconSize"),2))return false;
    settings->writeConfig();
    group.writeEntry("InitialSizeApplied",true);
    config->sync();
    return true;
}
bool DesktopPlugin::applyIconVisibility(bool visible) {
    auto *view=desktopFolderView();
    m_showIcons.setEnabled(view!=nullptr);
    if(!view)return false;
    if(m_iconsView!=view)delete m_hiddenInput.data();
    m_iconsView=view;
    if(!m_hiddenInput && view->parentItem())
        m_hiddenInput=new DesktopInputItem(view,PlasmaQuick::AppletQuickItem::itemForApplet(containment()));
    if(!visible && !m_hiddenInput) {m_showIcons.setEnabled(false);return false;}
    if(!visible) {
        if(auto *root=PlasmaQuick::AppletQuickItem::itemForApplet(containment())) {
            auto *model=QQmlProperty::read(root,QStringLiteral("folderViewLayer.model")).value<QObject *>();
            if(model && model->metaObject()->indexOfMethod("clearSelection()")>=0)
                QMetaObject::invokeMethod(model,"clearSelection",Qt::DirectConnection);
        }
    }
    view->setVisible(visible);
    if(m_hiddenInput) {m_hiddenInput->setVisible(!visible);m_hiddenInput->setEnabled(!visible);}
    m_showIcons.setChecked(visible);
    return true;
}
QObject *DesktopPlugin::desktopFolderModel() {
    auto *view=desktopFolderView();
    return view?view->property("model").value<QObject *>():nullptr;
}
void DesktopPlugin::refreshTrashIcon() {
    auto *model=qobject_cast<QAbstractItemModel *>(desktopFolderModel());
    if(!model)return;
    const int role=model->roleNames().key("url",-1);
    if(role<0)return;
    QList<QUrl> urls;
    for(int row=0;row<model->rowCount();++row) {
        const auto url=model->data(model->index(row,0),role).toUrl();
        if(url.fileName()==QLatin1String("org.winix.Desktop.Trash.desktop"))urls.append(url);
    }
    if(!urls.isEmpty())org::kde::KDirNotify::emitFilesChanged(urls);
}
QAction *DesktopPlugin::desktopRefreshAction() {
    return FolderViewBridge::action(desktopFolderModel(),QStringLiteral("refresh"));
}
QList<QAction *> DesktopPlugin::contextualActions() {
    auto *desktop=containment();
    if(!desktop) return {};
    NativeActions native;
    const auto actions=desktop->contextualActions();
    for(auto *a:actions) {
        if(a->objectName()==QLatin1String("paste") || a->objectName()==QLatin1String("edit_paste")) native.paste=a;
        else if(a->objectName()==QLatin1String("undo") || a->objectName()==QLatin1String("edit_undo")) native.undo=a;
        else if(a->objectName()==QLatin1String("newMenu")) native.create=a;
        else if(a->menu() && a->menu()->parent()
            && a->menu()->parent()->inherits("ViewPropertiesMenu")) native.view=a;
    }
    // QMenu in ViewPropertiesMenu has no parent on Plasma 6.3. Recognise
    // the native Sort By group's sentinel value when no QObject owner exists.
    if(!native.view) for(auto *a:actions) if(a->menu() && a!=native.create) {
        for(auto *sub:a->menu()->actions()) if(sub->menu() && !sub->menu()->actions().isEmpty()) {
            auto *first=sub->menu()->actions().first();
            if(first->isCheckable() && first->data().isValid() && first->data().toInt()==-1) native.view=a;
        }
    }
    native.personalise=desktop->internalAction(QStringLiteral("configure"));
    if(desktop->corona()) native.edit=desktop->corona()->action(QStringLiteral("edit mode"));
    auto config=desktop->config().group(QStringLiteral("General"));
    const auto url=config.readEntry("url",QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)));
    native.directory=url;
    if(!inlineNaming())m_builder.createTemplate={};
    else m_builder.createTemplate=[this](const QUrl &target,const QString &extension,const QString &name){m_experience.createTemplate(target,extension,name);};
    m_experience.attach(desktopFolderView());
    auto *newMenu=m_experience.newMenu(url);
    newMenu->setEnabled(native.create && native.create->isEnabled());
    native.create=newMenu;
    native.terminalAllowed=KAuthorized::authorizeAction(QStringLiteral("shell_access"));
    native.displayAllowed=KAuthorized::authorizeControlModule(QStringLiteral("kcm_kscreen.desktop"))
        && bool(KService::serviceByDesktopName(QStringLiteral("kcm_kscreen")));
    applyIconVisibility(m_iconsVisible);
    native.showDesktopIcons=&m_showIcons;
    native.refresh=desktopRefreshAction();
    auto result=m_builder.build(native);
    if(url.scheme()==QLatin1String("trash")) {
        result={m_builder.action(QStringLiteral("view")),m_builder.action(QStringLiteral("sort")),m_builder.action(QStringLiteral("refresh")),&m_trashSeparator1,
            m_builder.action(QStringLiteral("paste")),m_builder.action(QStringLiteral("undo"))};
        if(auto *empty=m_experience.nativeAction(QStringLiteral("emptyTrash"))) {
            MenuBuilder::bind(m_emptyTrash,empty,i18nd("winixdesktop","Empty Recycle Bin"));
            result.append(&m_emptyTrash);
        }
        result.append(&m_trashSeparator2);result.append(&m_trashProperties);
    }
    for(auto *a:result) if(a->menu()) prepare(*a->menu());
    return result;
}
void DesktopPlugin::prepare(QMenu &menu) {
    if(!m_menus.contains(&menu)) {
        m_menus.insert(&menu,{&menu,menu.style(),menu.font(),menu.testAttribute(Qt::WA_SetStyle),
            menu.testAttribute(Qt::WA_SetFont),menu.testAttribute(Qt::WA_TranslucentBackground),menu.toolTipsVisible()});
        connect(&menu,&QObject::destroyed,this,[this,key=&menu]{m_menus.remove(key);});
        connect(&menu,&QMenu::aboutToShow,this,[this,&menu] {
            m_style.prepare(menu);
            for(auto *a:menu.actions()) if(a->menu()) prepare(*a->menu());
        });
    }
    menu.setProperty("winixdesktop.styled",true);
    menu.setProperty("winixdesktop.owner",QVariant::fromValue(quintptr(&m_builder)));
    menu.setProperty("winixdesktop.experienceOwner",QVariant::fromValue(quintptr(&m_experience)));
    if(menu.property("winixdesktop.surface").toString()==QLatin1String("F1"))menu.setToolTipsVisible(true);
    m_style.prepare(menu);
    for(auto *a:menu.actions()) if(a->menu()) prepare(*a->menu());
}
bool DesktopPlugin::eventFilter(QObject *object,QEvent *event) {
#ifdef WINIX_DESKTOP_DIAGNOSTICS
    if(event->type()==QEvent::KeyPress && qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")==QLatin1String("1"))
        setProperty("winixdesktop.lastKey",QString::number(static_cast<QKeyEvent *>(event)->key())+QLatin1Char(':')+QString::fromLatin1(object->metaObject()->className()));
    if((event->type()==QEvent::MouseButtonPress || event->type()==QEvent::MouseButtonRelease) && qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")==QLatin1String("1")) {
        auto list=property("winixdesktop.mouseEvents").toStringList();
        auto *mouse=static_cast<QMouseEvent *>(event);
        list.append(QStringLiteral("%1:%2:%3:%4,%5").arg(int(event->type())).arg(QString::fromLatin1(object->metaObject()->className())).arg(int(mouse->button())).arg(mouse->globalPosition().x()).arg(mouse->globalPosition().y()));
        while(list.size()>16)list.removeFirst();setProperty("winixdesktop.mouseEvents",list);
    }
#endif
    if(event->type()==QEvent::MouseButtonPress && containment()) {
        auto *view=desktopFolderView();
        auto *mouse=static_cast<QMouseEvent *>(event);
        if(view && object==view->window() && mouse->button()==Qt::RightButton
            && mouse->modifiers()==Qt::NoModifier && !QApplication::activePopupWidget()) {
            bool widget=false;
            for(auto *applet:containment()->applets()) {
                auto *item=PlasmaQuick::AppletQuickItem::itemForApplet(applet);
                if(item && item->isVisible() && item->contains(item->mapFromScene(mouse->scenePosition()))) {widget=true;break;}
            }
            QQuickItem *target=nullptr;
            if(!widget && FolderViewBridge::refreshContextTarget(view,mouse->scenePosition(),&target) && !target) {
                auto *model=desktopFolderModel();
                // Match native blank-area semantics before opening containment actions.
                if(model && model->metaObject()->indexOfMethod("clearSelection()")>=0
                    && QMetaObject::invokeMethod(model,"clearSelection",Qt::DirectConnection)
                    && FolderViewBridge::openBackgroundMenu(containment(),mouse->globalPosition())) {
                    mouse->accept();return true;
                }
            }
        }
    }
    if(m_experience.input(object,event))return true;
    if(auto *menu=qobject_cast<QMenu *>(object); menu && (event->type()==QEvent::Polish || event->type()==QEvent::Show)) {
        bool ours=menu->property("winixdesktop.owner").value<quintptr>()==quintptr(&m_builder);
        for(auto *a:menu->actions())
            if(a->property("winixdesktop.owner").value<quintptr>()==quintptr(&m_builder)) {
                ours=true;m_rootMenu=menu;
                if(containment())menu->setProperty("winixdesktop.surface",containment()->config().group(QStringLiteral("General")).readEntry("url",QUrl{}).scheme()==QLatin1String("trash")?"A11":"A1");
                break;
            }
        if(!ours) {ours=m_experience.prepareMenu(*menu,event->type()==QEvent::Show);if(ours)m_rootMenu=menu;}
        if(ours) { prepare(*menu); if(event->type()==QEvent::Show) menu->adjustSize(); }
    }
    return Plasma::ContainmentActions::eventFilter(object,event);
}
#ifdef WINIX_DESKTOP_DIAGNOSTICS
QString DesktopPlugin::experienceState() {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return {};
    QJsonObject result;
    result.insert("operations",QJsonObject::fromVariantMap(m_experience.operationState()));
    result.insert("undoText",KIO::FileUndoManager::self()->undoText());
    result.insert("inlineNaming",inlineNaming());
    if(auto *view=desktopFolderView()) {
        auto *editor=view->property("editor").value<QObject *>();
        result.insert("editorVisible",editor && editor->property("visible").toBool());
        result.insert("editorText",editor?editor->property("text").toString():QString{});
        if(auto *item=qobject_cast<QQuickItem *>(editor)) {
            const auto point=item->mapToGlobal(QPointF(item->width()/2,item->height()/2));
            result.insert("editorX",point.x());result.insert("editorY",point.y());
        }
        result.insert("windowActive",view->window() && view->window()->isActive());
        result.insert("windowVisible",view->window() && view->window()->isVisible());
        if(view->window()) {
            result.insert("devicePixelRatio",view->window()->devicePixelRatio());
            result.insert("windowGeometry",QJsonArray{view->window()->x(),view->window()->y(),view->window()->width(),view->window()->height()});
            QJsonArray layers;
            for(auto *child:view->window()->children())if(child->property("keyboardInteractivity").isValid())layers.append(QJsonObject{
                {"class",child->metaObject()->className()},{"keyboard",child->property("keyboardInteractivity").toInt()},{"layer",child->property("layer").toInt()}});
            result.insert("layers",layers);
        }
        result.insert("mouseEvents",QJsonArray::fromStringList(property("winixdesktop.mouseEvents").toStringList()));
        result.insert("activePopup",QApplication::activePopupWidget()?QApplication::activePopupWidget()->metaObject()->className():"");
        result.insert("mouseGrabber",view->window() && view->window()->mouseGrabberItem()?view->window()->mouseGrabberItem()->metaObject()->className():"");
        result.insert("lastKey",QJsonValue::fromVariant(property("winixdesktop.lastKey")));
        auto *focus=view->window()?view->window()->activeFocusItem():nullptr;
        result.insert("focusClass",focus?focus->metaObject()->className():"");
        auto *text=m_experience.bridge()?m_experience.bridge()->property("textEditor").value<QObject *>():nullptr;
        result.insert("textFocus",text && text->property("activeFocus").toBool());
        result.insert("textClass",text?text->metaObject()->className():"");
        if (auto *area=qobject_cast<QQuickItem *>(text)) {
            QJsonObject metrics;
            for (const auto *name : {"width","height","contentWidth","contentHeight","leftPadding","rightPadding","topPadding","bottomPadding","textMargin","renderType","selectionStart","selectionEnd","selectedText"})
                metrics.insert(QLatin1String(name),QJsonValue::fromVariant(area->property(name)));
            const auto font=area->property("font").value<QFont>();
            metrics.insert("font",font.toString());
            if (auto *root=qobject_cast<QQuickItem *>(editor)) {
                const auto origin=root->mapToGlobal(QPointF{});
                metrics.insert("root",QJsonArray{origin.x(),origin.y(),root->width(),root->height()});
                if (auto *background=qobject_cast<QQuickItem *>(area->property("background").value<QObject *>())) {
                    const auto point=background->mapToGlobal(QPointF{});
                    metrics.insert("background",QJsonArray{point.x()-origin.x(),point.y()-origin.y(),background->width(),background->height()});
                }
                if (auto *target=root->property("targetItem").value<QObject *>())
                    if (auto *label=qobject_cast<QQuickItem *>((target->property("label").isValid()?target->property("label"):target->property("labelArea")).value<QObject *>())) {
                        metrics.insert("labelFont",label->property("font").value<QFont>().toString());
                        const auto point=label->mapToGlobal(QPointF{});
                        metrics.insert("label",QJsonArray{point.x(),point.y(),label->width(),label->height()});
                    }
            }
            if (auto *document=area->property("textDocument").value<QQuickTextDocument *>()) {
                auto *doc=document->textDocument();
                metrics.insert("document",QJsonArray{doc->size().width(),doc->size().height(),doc->documentMargin()});
                QJsonArray lines;
                for (auto block=doc->begin();block.isValid();block=block.next()) {
                    auto *layout=block.layout();
                    for(int i=0;i<layout->lineCount();++i) {
                        const auto line=layout->lineAt(i);
                        lines.append(QJsonObject{{"x",line.x()},{"y",layout->position().y()+line.y()},{"height",line.height()},{"width",line.naturalTextWidth()}});
                    }
                }
                metrics.insert("lines",lines);
            }
            result.insert("renameMetrics",metrics);
        }
        QJsonArray decorations;
        if(auto *grid=view->property("view").value<QObject *>())if(auto *content=qobject_cast<QQuickItem *>(grid->property("contentItem").value<QObject *>()))
            for(auto *item:content->childItems())if(item->property("isDir").toBool()) {
                auto *data=m_experience.delegateModel(item);
                auto *icon=item->property("iconArea").value<QObject *>();
                decorations.append(QJsonObject{{"name",FolderViewBridge::displayName(view,item)},{"modelClass",data?data->metaObject()->className():""},
                    {"decorationType",data?data->property("decoration").typeName():""},{"decorationName",data?data->property("decoration").value<QIcon>().name():""},
                    {"source",icon?icon->property("source").toString():""}});
            }
        result.insert("decorations",decorations);
        QJsonArray hoverButtons;
        if(auto *grid=view->property("view").value<QObject *>())if(auto *content=qobject_cast<QQuickItem *>(grid->property("contentItem").value<QObject *>()))
            for(auto *item:content->childItems())if(item->property("index").isValid() && !item->property("blank").toBool()) {
                auto *overlay=qobject_cast<QQuickItem *>(item->property("actionsOverlay").value<QObject *>());
                auto *implementation=FolderViewBridge::delegateImplementation(item);
                auto *button=implementation?implementation->property("popupButton").value<QObject *>():nullptr;
                auto *popup=item->property("popupDialog").value<QObject *>();
                auto *toolTip=item->property("toolTip").value<QObject *>();
                if(!toolTip && implementation)toolTip=implementation->property("toolTip").value<QObject *>();
                auto *label=(item->property("label").isValid()?item->property("label"):item->property("labelArea")).value<QObject *>();
                const auto corner=overlay?overlay->mapToGlobal(QPointF(8,8)):QPointF{};
                hoverButtons.append(QJsonObject{{"name",FolderViewBridge::displayName(view,item)},{"present",button!=nullptr},
                    {"visible",button && button->property("visible").toBool()},{"enabled",button && button->property("enabled").toBool()},
                    {"popup",popup!=nullptr},{"x",corner.x()},{"y",corner.y()},
                    {"toolTipPresent",toolTip!=nullptr},{"toolTipActive",toolTip && toolTip->property("active").toBool()},
                    {"containsMouse",toolTip && toolTip->property("containsMouse").toBool()},
                    {"labelTruncated",label && label->property("truncated").toBool()}});
            }
        result.insert("hoverButtons",hoverButtons);
        result.insert("surface",m_rootMenu?m_rootMenu->property("winixdesktop.surface").toString():QString{});
        result.insert("menu",m_rootMenu?MenuBuilder::inventory(m_rootMenu->actions()):QJsonArray{});
        result.insert("menuVisible",m_rootMenu && m_rootMenu->isVisible());
        QJsonObject menuPoints;
        if(m_rootMenu)for(auto *action:m_rootMenu->actions()) {
            const auto point=m_rootMenu->mapToGlobal(m_rootMenu->actionGeometry(action).center());
            menuPoints.insert(commandKey(*action),QJsonArray{point.x(),point.y()});
        }
        result.insert("menuPoints",menuPoints);
        result.insert("newVisible",m_builder.newMenu()->isVisible());
        QJsonArray newPoints;
        for(auto *action:m_builder.newMenu()->actions()) {
            const auto point=m_builder.newMenu()->mapToGlobal(m_builder.newMenu()->actionGeometry(action).center());
            newPoints.append(QJsonArray{point.x(),point.y()});
        }
        result.insert("newPoints",newPoints);
        result.insert("surfaceDetected",itemSurface(m_experience.selectedItems()));
        QJsonArray selectedMetadata;
        for(const auto &item:m_experience.selectedItems())selectedMetadata.append(QJsonObject{{"url",item.url().toString()},
            {"localPath",item.localPath()},{"mime",item.mimetype()},{"file",item.isFile()},{"link",item.isLink()}});
        result.insert("selectedMetadata",selectedMetadata);
        result.insert("selectedCount",m_experience.selectedItems().size());
        auto *band=view->property("rubberBand").value<QObject *>();
        result.insert("rubberBand",band!=nullptr);
        QJsonArray methods;
        auto *model=desktopFolderModel();
        if(model)for(int i=0;i<model->metaObject()->methodCount();++i)methods.append(QString::fromLatin1(model->metaObject()->method(i).methodSignature()));
        result.insert("methods",methods);
    }
    return QString::fromUtf8(QJsonDocument(result).toJson());
}
bool DesktopPlugin::selectTestItems(const QString &nameList) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    const auto names=nameList.split(u'|',Qt::SkipEmptyParts);
    auto *model=qobject_cast<QAbstractItemModel *>(desktopFolderModel());if(!model)return false;
    QMetaObject::invokeMethod(model,"clearSelection");
    const int role=model->roleNames().key("url",-1);int selected=0;
    for(int row=0;row<model->rowCount();++row)if(names.contains(model->data(model->index(row,0),role).toUrl().fileName())) {
        QMetaObject::invokeMethod(model,"setSelected",Q_ARG(int,row));++selected;
    }
    return selected==names.size();
}
bool DesktopPlugin::showItemMenu() {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    auto *view=desktopFolderView();auto *model=desktopFolderModel();
    return view && model && QMetaObject::invokeMethod(model,"openContextMenu",Qt::DirectConnection,Q_ARG(QQuickItem *,view),Q_ARG(Qt::KeyboardModifiers,Qt::NoModifier));
}
bool DesktopPlugin::triggerItemCommand(const QString &command) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1") || !m_rootMenu)return false;
    for(auto *a:m_rootMenu->actions())if(commandKey(*a)==command && a->isEnabled()){a->trigger();m_rootMenu->hide();return true;}
    return false;
}
bool DesktopPlugin::startTestCreation(int index) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    contextualActions();
    auto actions=m_builder.newMenu()->actions();
    if(index<0 || index>=actions.size() || !actions[index]->isEnabled() || actions[index]->isSeparator())return false;
    actions[index]->trigger();return true;
}
bool DesktopPlugin::setTestEditorText(const QString &text) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    auto *view=desktopFolderView();auto *editor=view?view->property("editor").value<QObject *>():nullptr;
    if(!editor || !editor->setProperty("text",text))return false;
    if(auto *textArea=m_experience.bridge()?m_experience.bridge()->property("textEditor").value<QObject *>():nullptr)
        QMetaObject::invokeMethod(textArea,"adjustSize");
    return true;
}
bool DesktopPlugin::setTestDirectory(const QString &url) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1") || !containment())return false;
    if(!QQmlProperty::write(containment()->configuration(),QStringLiteral("url"),url))return false;
    containment()->configuration()->writeConfig();return true;
}
QString DesktopPlugin::testClipboardText() {
    return qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")==QLatin1String("1")?QApplication::clipboard()->text():QString{};
}
QString DesktopPlugin::inspect() {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS")) return {};
    if(containment()) Q_EMIT containment()->contextualActionsAboutToShow();
    return QString::fromUtf8(QJsonDocument(MenuBuilder::inventory(contextualActions())).toJson());
}
QString DesktopPlugin::nativeActions() {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS") || !containment()) return {};
    return QString::fromUtf8(QJsonDocument(MenuBuilder::inventory(containment()->contextualActions())).toJson());
}
QString DesktopPlugin::desktopViewState() {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS") || !containment())return {};
    auto *view=desktopFolderView();
    QJsonObject state{{"supported",view!=nullptr},{"iconsWanted",m_iconsVisible},
        {"menuVisible",m_rootMenu && m_rootMenu->isVisible()}};
    state.insert("containmentId",int(containment()->id()));
    state.insert("containmentPlugin",containment()->pluginMetaData().pluginId());
    state.insert("uiReady",containment()->isUiReady());
    const auto config=containment()->config().group(QStringLiteral("General"));
    state.insert("iconSize",config.readEntry("iconSize",3));
    for(const auto *key:{"arrangement","alignment","filterMode"})state.insert(QLatin1String(key),config.readEntry(key,0));
    state.insert("previews",config.readEntry("previews",true));
    state.insert("locked",config.readEntry("locked",false));
    state.insert("filterPattern",config.readEntry("filterPattern",QStringLiteral("*")));
    state.insert("filterMimeTypes",QJsonArray::fromStringList(config.readEntry("filterMimeTypes",QStringList{})));
    QJsonObject settings;
    const auto entries=config.entryMap();
    for(auto it=entries.cbegin();it!=entries.cend();++it)settings.insert(it.key(),it.value());
    state.insert("settings",settings);
    if(auto *model=qobject_cast<QAbstractItemModel *>(desktopFolderModel())) {
        const auto roles=model->roleNames();
        QJsonArray items;
        for(int row=0;row<model->rowCount();++row) {
            const auto index=model->index(row,0);
            QJsonObject item{{"name",model->data(index,Qt::DisplayRole).toString()}};
            for(auto it=roles.cbegin();it!=roles.cend();++it)
                if(it.value()=="url" || it.value()=="size" || it.value()=="selected")
                    item.insert(QString::fromLatin1(it.value()),QJsonValue::fromVariant(model->data(index,it.key())));
            auto source=index;
            while(auto *proxy=qobject_cast<const QAbstractProxyModel *>(source.model()))source=proxy->mapToSource(source);
            if(auto *directory=qobject_cast<const KDirModel *>(source.model())) {
                item.insert("bytes",qint64(directory->itemForIndex(source).size()));
                item.insert("icon",directory->itemForIndex(source).iconName());
            }
            items.append(item);
        }
        state.insert("items",items);
        QJsonObject modelSettings;
        for(const auto *key:{"url","resolvedUrl","sortMode","sortDesc","sortDirsFirst","locked","previews",
            "previewPlugins","filterMode","filterPattern","filterMimeTypes","showHiddenFiles"})
            modelSettings.insert(QLatin1String(key),QJsonValue::fromVariant(model->property(key)));
        state.insert("modelSettings",modelSettings);
        if(auto *lister=model->findChild<KDirLister *>()) {
            state.insert("autoUpdate",lister->autoUpdate());
            state.insert("listingFinished",lister->isFinished());
        }
        QJsonArray watchers;
        for(auto *watcher:model->findChildren<QFileSystemWatcher *>())watchers.append(QJsonObject{
            {"blocked",watcher->signalsBlocked()},{"paths",QJsonArray::fromStringList(watcher->directories())}});
        state.insert("fileWatchers",watchers);
        state.insert("cacheWatcherBlocked",KDirWatch::self()->signalsBlocked());
    }
    if(view) {
        for(const auto *key:{"visible","flow","layoutDirection","cellWidth","cellHeight","locked"})
            state.insert(QStringLiteral("view.")+QLatin1String(key),QJsonValue::fromVariant(view->property(key)));
        if(auto *grid=view->property("view").value<QObject *>()) {
            state.insert("view.count",grid->property("count").toInt());
            QJsonObject iconSlots;
            if(auto *positioner=qobject_cast<QAbstractItemModel *>(grid->property("model").value<QObject *>())) {
                const auto roles=positioner->roleNames();
                const int urlRole=roles.key("url",-1);
                if(urlRole>=0)for(int row=0;row<positioner->rowCount();++row) {
                    const auto url=positioner->data(positioner->index(row,0),urlRole).toUrl().toString();
                    if(!url.isEmpty())iconSlots.insert(url,row);
                }
            }
            state.insert("slots",iconSlots);
            QJsonObject geometry;
            if(auto *content=qobject_cast<QQuickItem *>(grid->property("contentItem").value<QObject *>()))
                for(auto *item:content->childItems())if(item->property("blank").isValid() && !item->property("blank").toBool())
                    {
                        auto *icon=qobject_cast<QQuickItem *>(item->property("iconArea").value<QObject *>());
                        const auto global=icon?icon->mapToGlobal(QPointF(icon->width()/2,icon->height()/2)):item->mapToGlobal(QPointF(20,20));
                        geometry.insert(FolderViewBridge::displayName(view,item),QJsonObject{{"x",item->x()},{"y",item->y()},
                            {"index",item->property("index").toInt()},{"globalX",global.x()},{"globalY",global.y()}});
                    }
            state.insert("geometry",geometry);
        }
        if(auto *model=qobject_cast<QAbstractItemModel *>(view->property("model").value<QObject *>()))state.insert("modelRows",model->rowCount());
    }
    return QString::fromUtf8(QJsonDocument(state).toJson());
}
bool DesktopPlugin::setTestAutoUpdate(bool enabled) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS") || qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    auto *model=desktopFolderModel();
    auto *proxy=qobject_cast<QAbstractProxyModel *>(model);
    auto *directory=proxy?qobject_cast<KDirModel *>(proxy->sourceModel()):nullptr;
    auto *lister=directory?directory->dirLister():nullptr;
    if(!lister)return false;
    lister->setAutoUpdate(enabled);
    // KIO shares its directory cache with other listers in plasmashell.
    // Suppress that cache's watcher as well, exclusively in the isolated test.
    KDirWatch::self()->blockSignals(!enabled);
    // Some distribution builds also watch the desktop through a model-owned
    // QFileSystemWatcher. Pause those signals only in this disposable QA session.
    for(auto *watcher:model->findChildren<QFileSystemWatcher *>())watcher->blockSignals(!enabled);
    return lister->autoUpdate()==enabled;
}
bool DesktopPlugin::setTestSort(int mode) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS") || qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    auto *sort=m_builder.sortMenu();
    if(sort)for(auto *action:sort->actions())
        if(action->isCheckable() && action->data().isValid() && action->data().toInt()==mode && action->isEnabled()) {
            action->trigger();return true;
        }
    return false;
}
bool DesktopPlugin::moveTestIcon(int from,int to) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS") || qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    auto *view=desktopFolderView();
    auto *grid=view?view->property("view").value<QObject *>():nullptr;
    auto *positioner=grid?grid->property("model").value<QObject *>():nullptr;
    if(!positioner || !positioner->property("enabled").toBool() || from<0 || to<0 || to>100)return false;
    int moved=-1;
    return QMetaObject::invokeMethod(positioner,"move",Qt::DirectConnection,Q_RETURN_ARG(int,moved),
        Q_ARG(QVariantList,QVariantList({from,to}))) && moved==to;
}
QString DesktopPlugin::dialogs() {
    QJsonArray rows;
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS"))return {};
    for(auto *widget:QApplication::topLevelWidgets())if(auto *dialog=qobject_cast<QDialog *>(widget);dialog && dialog->isVisible()) {
        QJsonObject row{{"title",dialog->windowTitle()},{"class",dialog->metaObject()->className()}};
        QJsonArray fields,buttons,labels;
        for(auto *line:dialog->findChildren<QLineEdit *>())fields.append(line->text());
        for(auto *label:dialog->findChildren<QLabel *>())labels.append(label->text());
        for(auto *button:dialog->findChildren<QPushButton *>())buttons.append(QJsonObject{{"text",button->text()},{"enabled",button->isEnabled()}});
        row.insert("fields",fields);row.insert("buttons",buttons);row.insert("labels",labels);rows.append(row);
    }
    return QString::fromUtf8(QJsonDocument(rows).toJson());
}
bool DesktopPlugin::showMenu(int x,int y) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS") || !containment()) return false;
    auto *item=PlasmaQuick::AppletQuickItem::itemForApplet(containment());
    return item && QMetaObject::invokeMethod(item,"openContextMenu",Qt::DirectConnection,Q_ARG(QPointF,QPointF(x,y)));
}
bool DesktopPlugin::activate(const QString &id) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS")) return false;
    if(auto *a=m_builder.action(id); a && a->isEnabled()) {a->trigger();return true;}
    return false;
}
bool DesktopPlugin::testEditorMenu(bool show) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    auto *view=desktopFolderView();auto *editor=view?view->property("editor").value<QObject *>():nullptr;
    if(!editor || !editor->property("visible").toBool())return false;
    if(show)m_experience.showEditorMenu(60,60);
    else FolderViewBridge::clearNamingTarget(editor);
    return true;
}
bool DesktopPlugin::showTestDropMenu(const QString &source,const QString &destination) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1"))return false;
    auto *mime=new QMimeData;mime->setUrls({QUrl::fromLocalFile(source)});
    QDropEvent event(QPointF(40,40),Qt::CopyAction|Qt::MoveAction|Qt::LinkAction,mime,Qt::RightButton,Qt::NoModifier);
    auto *job=KIO::drop(&event,QUrl::fromLocalFile(destination));if(!job){delete mime;return false;}
    if(auto *view=desktopFolderView())KJobWindows::setWindow(job,view->window());
    connect(job,&KJob::result,mime,&QObject::deleteLater);
    return QMetaObject::invokeMethod(&m_experience,"prepareDrop",Qt::DirectConnection,Q_ARG(KIO::DropJob *,job),Q_ARG(QMimeData *,mime),Q_ARG(int,40),Q_ARG(int,40));
}
bool DesktopPlugin::captureTestMenuTree(const QString &directory) {
    if(qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")!=QLatin1String("1") || !m_rootMenu)return false;
    QDir().mkpath(directory);
    const auto save=[&](QMenu *menu,const QString &stem,const QString &parentLabel) {
        menu->ensurePolished();menu->adjustSize();
        QJsonArray rows;
        for(auto *a:menu->actions())if(a->isVisible()) {
            const auto rect=menu->actionGeometry(a);
            if(rect.isEmpty())continue;
            rows.append(QJsonObject{{"label",a->text().section(u'\t',0,0).remove(u'&')},{"separator",a->isSeparator()},
                {"enabled",a->isEnabled()},{"checkable",a->isCheckable()},{"checked",a->isChecked()},
                {"submenu",a->menu()!=nullptr},{"default",menu->defaultAction()==a},
                {"rect",QJsonArray{rect.x(),rect.y(),rect.width(),rect.height()}}});
        }
        QFile json(directory+u'/'+stem+QStringLiteral(".json"));if(!json.open(QIODevice::WriteOnly))return false;
        json.write(QJsonDocument(QJsonObject{{"parentLabel",parentLabel},{"width",menu->width()},{"height",menu->height()},{"rows",rows}}).toJson());
        return menu->grab().save(directory+u'/'+stem+QStringLiteral(".png"));
    };
    m_rootMenu->setActiveAction(nullptr);
    if(!save(m_rootMenu,QStringLiteral("root"),{}))return false;
    int index=0;
    QList<QPointer<QAction>> actions;for(auto *a:m_rootMenu->actions())actions.append(a);
    for(const auto &a:actions)if(m_rootMenu && a && a->isVisible() && a->isEnabled() && a->menu()) {
        QPointer<QMenu> child=a->menu();const auto label=a->text().section(u'\t',0,0).remove(u'&');m_rootMenu->setActiveAction(a);
        const auto key=m_rootMenu->layoutDirection()==Qt::RightToLeft?Qt::Key_Left:Qt::Key_Right;
        QKeyEvent press(QEvent::KeyPress,key,Qt::NoModifier),release(QEvent::KeyRelease,key,Qt::NoModifier);
        QCoreApplication::sendEvent(m_rootMenu,&press);QCoreApplication::sendEvent(m_rootMenu,&release);
        for(int attempt=0;attempt<25 && child && !child->isVisible();++attempt) {
            QEventLoop loop;QTimer::singleShot(20,&loop,&QEventLoop::quit);loop.exec();
        }
        if(!m_rootMenu || !child || !child->isVisible())return false;
        QEventLoop paint;QTimer::singleShot(80,&paint,&QEventLoop::quit);paint.exec();
        if(!m_rootMenu || !child)return false;child->setActiveAction(nullptr);
        if(!save(child,QStringLiteral("sub-%1").arg(index++),label))return false;
        QKeyEvent backPress(QEvent::KeyPress,key==Qt::Key_Left?Qt::Key_Right:Qt::Key_Left,Qt::NoModifier);
        QCoreApplication::sendEvent(child,&backPress);
        QEventLoop close;QTimer::singleShot(30,&close,&QEventLoop::quit);close.exec();
        if(child && child->isVisible())child->close();if(m_rootMenu)m_rootMenu->setActiveAction(nullptr);
    }
    return true;
}
bool DesktopPlugin::capture(const QString &path,const QString &id) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS")) return false;
    if(id==QLatin1String("desktop")) {
        auto *view=desktopFolderView();
        return view && view->window() && view->window()->grabWindow().save(path);
    }
    if(id==QLatin1String("dialog")) {
        for(auto *widget:QApplication::topLevelWidgets())if(qobject_cast<QDialog *>(widget) && widget->isVisible())return widget->grab().save(path);
        return false;
    }
    QMenu *menu=m_rootMenu;
    if(!id.isEmpty()) {
        auto *action=m_builder.action(id);
        menu=action?action->menu():nullptr;
    }
    if(!menu) return false;
    menu->ensurePolished();
    menu->adjustSize();
    return menu->grab().save(path);
}
bool DesktopPlugin::createTestItem(int index,const QString &name) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS")) return false;
    auto actions=m_builder.newMenu()->actions();
    if(index<0 || index>=actions.size() || actions[index]->isSeparator()) return false;
    QSet<QWidget *> previous;
    for(auto *widget:QApplication::topLevelWidgets()) if(widget->isVisible()) previous.insert(widget);
    auto *waitDialog=new QTimer(this);
    waitDialog->setInterval(50);
    const bool inlineCore=inlineNaming() && (index==0 || (index>=2 && index<=5));
    connect(waitDialog,&QTimer::timeout,this,[this,previous,name,waitDialog,inlineCore] {
        if(inlineCore) {
            auto *view=desktopFolderView();auto *editor=view?view->property("editor").value<QObject *>():nullptr;
            if(!editor || !editor->property("visible").toBool())return;
            setTestEditorText(name);QMetaObject::invokeMethod(editor,"commit");
            waitDialog->stop();waitDialog->deleteLater();return;
        }
        for(auto *widget:QApplication::topLevelWidgets()) {
            auto *dialog=qobject_cast<QDialog *>(widget);
            if(!dialog || previous.contains(dialog) || !dialog->isVisible()) continue;
            if(auto *input=qobject_cast<QInputDialog *>(dialog)) input->setTextValue(name);
            else if(auto *line=dialog->findChild<QLineEdit *>()) line->setText(name);
            else continue;
            if(auto *box=dialog->findChild<QDialogButtonBox *>();box && box->button(QDialogButtonBox::Ok)) {
                auto *button=box->button(QDialogButtonBox::Ok);
                auto *timer=new QTimer(dialog);
                timer->setInterval(50);
                connect(timer,&QTimer::timeout,dialog,[timer,button] {
                    if(button->isEnabled()) {timer->stop();button->click();timer->deleteLater();}
                });
                QTimer::singleShot(6000,timer,&QObject::deleteLater);
                QTimer::singleShot(700,timer,[timer]{timer->start();});
            }
            else dialog->accept();
            waitDialog->stop();
            waitDialog->deleteLater();
            return;
        }
    });
    QTimer::singleShot(8000,waitDialog,&QObject::deleteLater);
    waitDialog->start();
    actions[index]->trigger();
    return true;
}
void DesktopPlugin::closeMenu() {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS")) return;
    for(const auto &state:std::as_const(m_menus)) if(state.menu) state.menu->close();
}
bool DesktopPlugin::confirmTestItem(const QString &name) {
    if(!qEnvironmentVariableIsSet("WINIX_DESKTOP_DIAGNOSTICS"))return false;
    const bool privateDefault=qEnvironmentVariable("WINIX_DESKTOP_ISOLATED_QA")==QLatin1String("1")
        && name.startsWith(QLatin1String("New ")) && !name.contains(u'/');
    if(!name.startsWith(QLatin1String("Winix-Desktop-QA-")) && !privateDefault)return false;
    const auto match=privateDefault?QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+u'/'+name:name;
    for(auto *widget:QApplication::topLevelWidgets()) {
        auto *dialog=qobject_cast<QDialog *>(widget);
        if(!dialog || !dialog->isVisible())continue;
        bool matches=false;
        for(auto *label:dialog->findChildren<QLabel *>()) if(label->text().contains(match))matches=true;
        for(auto *view:dialog->findChildren<QAbstractItemView *>()) if(view->model())
            if(!view->model()->match(view->model()->index(0,0),Qt::DisplayRole,name,1,Qt::MatchContains|Qt::MatchRecursive).isEmpty())matches=true;
        if(!matches)continue;
        if(auto *box=dialog->findChild<QDialogButtonBox *>())for(auto *button:box->buttons()) {
            const auto role=box->buttonRole(button);
            if(role==QDialogButtonBox::YesRole || role==QDialogButtonBox::AcceptRole || role==QDialogButtonBox::DestructiveRole) {
                button->click();return true;
            }
        }
    }
    return false;
}
#endif
}
#include "desktopplugin.moc"
