// SPDX-License-Identifier: GPL-2.0-or-later
#include "desktopexperience.h"
#include "folderviewbridge.h"
#include "experiencepreferences.h"
#include "itemmenus.h"
#include "menustyle.h"
#include "samefolderpaste.h"
#include "defaultitemcreation_p.h"
#include <KAuthorized>
#include <KDesktopFile>
#include <KFileItemListProperties>
#include <KFileItemActions>
#include <KApplicationTrader>
#include <KFilePlacesModel>
#include <KPluginMetaData>
#include <KIO/DropJob>
#include <KService>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KWindowSystem>
#include <KWaylandExtras>
#include <KJobWindows>
#include <algorithm>
#include <utility>
#include <KIO/CopyJob>
#include <KIO/FileUndoManager>
#include <KIO/PasteJob>
#include <KIO/Paste>
#include <KIO/JobUiDelegateFactory>
#include <KIO/StoredTransferJob>
#include <KIO/RenameFileDialog>
#include <KPropertiesDialog>
#include <KLocalizedString>
#include <KUrlMimeData>
#include <KTerminalLauncherJob>
#include <QAbstractItemModel>
#include <QAbstractProxyModel>
#include <KDirModel>
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQmlProperty>
#include <QQuickWindow>
#include <QTimer>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QCryptographicHash>
#include <QDir>
#include <QProcess>
#include <QSaveFile>
namespace WinixDesktop {
DesktopExperience::DesktopExperience(QObject *parent):QObject(parent),m_new(nullptr,nullptr,this) {
    m_places=new KFilePlacesModel(this);
    m_new.setModal(false);
    connect(&m_new,&DesktopNewFileMenu::directoryCreationStarted,this,&DesktopExperience::focusForNaming);
    connect(&m_new,&DesktopNewFileMenu::fileCreationStarted,this,&DesktopExperience::focusForNaming);
    connect(KWaylandExtras::self(),&KWaylandExtras::xdgActivationTokenArrived,this,[this](int serial,const QString &token){
        if(!m_tokenPending || quint32(serial)!=m_activationSerial)return;
        m_tokenPending=false;m_activationToken=token;activateNaming();
    });
    connect(&m_new,&DesktopNewFileMenu::itemCreatedForNaming,this,[this](const QUrl &url){nameCreated(url);});
    connect(&m_new,&DesktopNewFileMenu::errorMessage,this,[](const QString &error){QMessageBox::warning(nullptr,i18nd("winixdesktop","Create new item"),error);});
    m_naming.setInterval(60);
    connect(&m_naming,&QTimer::timeout,this,[this] {
        if(!m_model || !m_view || m_toName.isEmpty()){m_naming.stop();return;}
        const auto url=m_toName.first();
        auto *model=qobject_cast<QAbstractItemModel *>(m_model);
        const int role=model->roleNames().key("url",-1);
        int row=-1;
        for(int i=0;i<model->rowCount();++i) {
            auto shown=model->data(model->index(i,0),role).toUrl();
            if(shown==url || (shown.scheme()==QLatin1String("desktop") && QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+shown.path())==url)){row=i;break;}
        }
        if(row>=0) {
            QMetaObject::invokeMethod(m_model,"clearSelection");
            QMetaObject::invokeMethod(m_model,"setSelected",Q_ARG(int,row));
            if(FolderViewBridge::namingTargetReady(m_view,row)) {
                m_view->forceActiveFocus();QMetaObject::invokeMethod(m_view,"rename");activateNaming();
                if(m_editor && m_editor->isVisible()){m_toName.removeFirst();m_namingAttempts=0;return;}
            }
        }
        if(++m_namingAttempts>=100) {m_toName.removeFirst();m_namingAttempts=0;}
    });
}
DesktopExperience::~DesktopExperience() {
    delete m_bridge.data();
    if(m_editor && m_view && m_view->property("editor").value<QObject *>()==m_editor)FolderViewBridge::setNamingEditor(m_view,m_originalEditor);
    delete m_editor.data();
    for(const auto &c:m_connections)disconnect(c);
    for(const auto &pair:{qMakePair(QStringLiteral("paste"),"paste"),qMakePair(QStringLiteral("pasteto"),"pasteTo")})
        if(auto *a=nativeAction(pair.first))connect(a,&QAction::triggered,m_model,[model=m_model,method=pair.second]{if(model)QMetaObject::invokeMethod(model,method);});
}
bool DesktopExperience::attach(QQuickItem *view) {
    if(!view)return false;
    if(m_view==view && m_bridge && m_editor && view->property("editor").value<QObject *>()==m_editor)return true;
    QQmlContext *nativeContext=nullptr;
    QQuickItem *listener=nullptr;
    if(!FolderViewBridge::namingHooks(view,&nativeContext,&listener))return false;
    QPointer<QQuickItem> existing=qobject_cast<QQuickItem *>(view->property("editor").value<QObject *>());
    if(existing && existing!=m_editor && existing->isVisible())return false;
    delete m_bridge.data();
    if(existing==m_editor)existing=m_originalEditor;
    if(m_editor && m_view && m_view->property("editor").value<QObject *>()==m_editor)FolderViewBridge::setNamingEditor(m_view,m_originalEditor);
    delete m_editor.data();
    for(const auto &c:m_connections)disconnect(c);
    m_connections.clear();
    m_view=view;m_model=view->property("model").value<QObject *>();
    QQmlComponent naming(qmlEngine(view),QUrl(QStringLiteral("qrc:/winixdesktop/qml/RenameEditor.qml")));
    auto *editor=qobject_cast<QQuickItem *>(naming.createWithInitialProperties({{"controller",QVariant::fromValue(this)},{"dark",MenuStyle::dark()}},nativeContext));
    m_nativeNaming=false;
    if(!editor || !FolderViewBridge::setNamingEditor(view,editor)) {
        delete editor;
        // New Folder View types its editor property and supplies a bound
        // factory. Use that exact native type and its native commit callback.
        editor=FolderViewBridge::createNativeEditor(view,nativeContext);
        if(!editor || !FolderViewBridge::setNamingEditor(view,editor)){delete editor;return false;}
        m_nativeNaming=true;
    }
    m_originalEditor=existing;m_editor=editor;editor->setParent(this);editor->setParentItem(listener);
    QQmlComponent component(qmlEngine(view),QUrl(QStringLiteral("qrc:/winixdesktop/qml/Experience.qml")));
    auto *context=new QQmlContext(qmlContext(view),this);
    auto *bridge=component.createWithInitialProperties({{"folderView",QVariant::fromValue(view)},
        {"controller",QVariant::fromValue(this)},{"dark",MenuStyle::dark()},
        {"fullSelection",experience("FullItemSelection")},{"nativeNaming",m_nativeNaming}},context);
    if(!bridge){FolderViewBridge::setNamingEditor(view,m_originalEditor);delete m_editor.data();delete context;return false;}
    context->setParent(bridge);bridge->setParent(this);m_bridge=bridge;
    m_connections.append(connect(m_model,SIGNAL(popupMenuAboutToShow(KIO::DropJob*,QMimeData*,int,int)),this,SLOT(prepareDrop(KIO::DropJob*,QMimeData*,int,int))));
    m_connections.append(connect(m_model,SIGNAL(requestRename()),this,SLOT(renameRequested())));
    m_connections.append(connect(QApplication::clipboard(),&QClipboard::dataChanged,this,[this]{
        if(m_model)QMetaObject::invokeMethod(m_model,"updateActions");
    }));
    for(const auto &name:{QStringLiteral("paste"),QStringLiteral("pasteto")})if(auto *a=nativeAction(name)) {
        // Replace only the known Plasma 6.3 action-to-model callback. Other
        // listeners, keyboard handling, action state and clipboard owner survive.
        disconnect(a,SIGNAL(triggered(bool)),m_model,nullptr);
        m_connections.append(connect(a,&QAction::triggered,this,[this,name]{paste(name==QLatin1String("pasteto"));}));
    }
    return true;
}
QAction *DesktopExperience::nativeAction(const QString &name) const {
    return FolderViewBridge::action(m_model,name);
}
QUrl DesktopExperience::directory() const {
    if(!m_model)return {};
    auto value=m_model->property("resolvedUrl").toUrl();
    if(value.isEmpty())value=m_model->property("url").toUrl();
    if(value.scheme()==QLatin1String("desktop"))
        value=QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+value.path()).adjusted(QUrl::NormalizePathSegments);
    return value;
}
DesktopNewFileMenu *DesktopExperience::newMenu(const QUrl &url) {
    m_new.setWorkingDirectory(url);m_new.checkUpToDate();return &m_new;
}
void DesktopExperience::createTemplate(const QUrl &url,const QString &extension,const QString &name) {
    focusForNaming();
    auto *creation=new DefaultItemCreation(url,name,QStringLiteral(":/winixdesktop/templates/blank")+extension,this);
    creation->completed=[this](const QUrl &created){nameCreated(created);};
    creation->failed=[](const QString &error){QMessageBox::warning(nullptr,i18nd("winixdesktop","Create new item"),error);};
    creation->start();
}
void DesktopExperience::nameCreated(const QUrl &url) {
    m_toName.append(url);m_namingAttempts=0;m_naming.start();
}
bool DesktopExperience::renameSelection() {
    const auto items=selectedItems();
    if(items.size()<2)return false;
    auto *action=nativeAction(QStringLiteral("rename"));
    if(!action || !action->isEnabled())return false;
    FolderViewBridge::clearNamingTarget(m_editor);
    if(m_batchRename){m_batchRename->raise();m_batchRename->activateWindow();return true;}
    auto *dialog=new KIO::RenameFileDialog(items,nullptr);m_batchRename=dialog;
    // New KIO enumeration jobs retain the dialog's naming strategy after
    // accept() hides the window. Keep it alive until the operation completes.
    connect(dialog,&QDialog::rejected,dialog,&QObject::deleteLater);
    connect(dialog,&KIO::RenameFileDialog::renamingFinished,dialog,&QObject::deleteLater);
    connect(dialog,&KIO::RenameFileDialog::error,dialog,&QObject::deleteLater);
    connect(dialog,&QDialog::finished,this,[this,dialog]{
        // A finished dialog can survive until an outer popup loop unwinds.
        // The next rename must use the current selection, not that hidden dialog.
        if(m_batchRename==dialog)m_batchRename.clear();
    });
    connect(this,&QObject::destroyed,dialog,[dialog]{if(dialog->isVisible())dialog->reject();});
    connect(dialog,&KIO::RenameFileDialog::error,this,[](KJob *job){QMessageBox::warning(nullptr,i18nd("winixdesktop","Rename"),job->errorString());});
    dialog->winId();
    if(dialog->windowHandle() && m_view)dialog->windowHandle()->setTransientParent(m_view->window());
    dialog->open();return true;
}
void DesktopExperience::renameRequested() {
    if(!renameSelection())focusForNaming();
}
void DesktopExperience::commitNaming(QObject *editor) {
    if(!m_view || editor!=m_editor || !m_model)return;
    auto *target=editor->property("targetItem").value<QObject *>();
    const auto name=editor->property("text").toString();
    auto *grid=m_view->property("view").value<QObject *>();
    auto *positioner=grid?grid->property("model").value<QObject *>():nullptr;
    int row=-1;
    if(target && positioner && QMetaObject::invokeMethod(positioner,"map",Q_RETURN_ARG(int,row),Q_ARG(int,target->property("index").toInt())) && row>=0) {
        auto *model=qobject_cast<QAbstractItemModel *>(m_model);
        auto index=model->index(row,0);
        while(auto *proxy=qobject_cast<const QAbstractProxyModel *>(index.model()))index=proxy->mapToSource(index);
        if(auto *directoryModel=qobject_cast<const KDirModel *>(index.model())) {
            const auto item=directoryModel->itemForIndex(index);
            if(!name.isEmpty() && name!=item.text() && name!=QLatin1String(".") && name!=QLatin1String("..")) {
                auto destination=item.url().adjusted(QUrl::RemoveFilename);
                destination.setPath(destination.path()+KIO::encodeFileName(name));
                // KDirModel 6.13 records a SimpleJob rename without basic
                // operations; its Undo command does nothing. Use Explorer's
                // CopyJob rename policy so KDE records the actual operation.
                auto *job=KIO::moveAs(item.url(),destination,KIO::HideProgressInfo);
#ifdef WINIX_DESKTOP_DIAGNOSTICS
                setProperty("winixdesktop.lastRenameSource",item.url());setProperty("winixdesktop.lastRenameDestination",destination);
                setProperty("winixdesktop.lastRenameJob",QString::fromLatin1(job->metaObject()->className()));
#endif
                job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled,nullptr));
                KJobWindows::setWindow(job,m_view->window());
                KIO::FileUndoManager::self()->recordJob(KIO::FileUndoManager::Rename,{item.url()},destination,job);
                connect(directoryModel,&QAbstractItemModel::dataChanged,m_model,[model=m_model]{if(model)QMetaObject::invokeMethod(model,"itemRenamed");},Qt::SingleShotConnection);
            }
        }
    }
    FolderViewBridge::clearNamingTarget(editor);
    if(auto *item=qobject_cast<QQuickItem *>(grid))item->forceActiveFocus();
    m_focusRequested=false;
}
void DesktopExperience::captureActivation(QWindow *window) {
    if(!window || !KWindowSystem::isPlatformWayland())return;
    m_activationToken.clear();m_activationSerial=KWaylandExtras::lastInputSerial(window);m_tokenPending=true;
    // Capture while the menu still owns the triggering input serial. Requesting
    // activation after its popup surface has closed loses that authorization.
    KWaylandExtras::requestXdgActivationToken(window,m_activationSerial,QGuiApplication::desktopFileName());
}
void DesktopExperience::focusForNaming() {
    m_focusRequested=true;activateNaming();
}
void DesktopExperience::activateNaming() {
    auto *editor=m_view?m_view->property("editor").value<QObject *>():nullptr;
    if(!m_focusRequested || !editor || !editor->property("visible").toBool() || !m_view->window())return;
    if(KWindowSystem::isPlatformWayland() && (m_tokenPending || m_activationToken.isEmpty()))return;
    if(!m_activationToken.isEmpty())KWindowSystem::setCurrentXdgActivationToken(std::exchange(m_activationToken,{}));
    KWindowSystem::activateWindow(m_view->window());m_focusRequested=false;
    if(auto *text=qobject_cast<QQuickItem *>(m_bridge?m_bridge->property("textEditor").value<QObject *>():nullptr))text->forceActiveFocus();
}
KFileItemList DesktopExperience::selectedItems() const {
    KFileItemList items;
    const auto *model=qobject_cast<QAbstractItemModel *>(m_model);
    if(!model)return items;
    const auto roles=model->roleNames();
    const int selected=roles.key("selected",-1),url=roles.key("url",-1);
    if(selected<0 || url<0)return items;
    for(int row=0;row<model->rowCount();++row) {
        auto index=model->index(row,0);
        if(model->data(index,selected).toBool()) {
            auto source=index;
            while(auto *proxy=qobject_cast<const QAbstractProxyModel *>(source.model()))source=proxy->mapToSource(source);
            if(auto *directoryModel=qobject_cast<const KDirModel *>(source.model()))items.append(directoryModel->itemForIndex(source));
            else items.append(KFileItem(model->data(index,url).toUrl()));
        }
    }
    return items;
}
void DesktopExperience::copyItems(const QList<QUrl> &urls,const QUrl &dest) {
    auto *job=KIO::copy(urls,dest);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled,nullptr));
    configureSameFolderPaste(*job,nullptr);
    KIO::FileUndoManager::self()->recordCopyJob(job);
}
void DesktopExperience::paste(bool intoFolder) {
    const auto *mime=QApplication::clipboard()->mimeData();
    QUrl dest=directory();
    if(intoFolder){const auto items=selectedItems();if(items.size()!=1)return;dest=items.first().url();}
    auto urls=KUrlMimeData::urlsFromMimeData(mime);
    const bool cut=mime->data(QStringLiteral("application/x-kde-cutselection"))=="1";
    bool same=false;
    const auto identity=[](QUrl url) {
        if(url.scheme()==QLatin1String("desktop"))url=QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+url.path());
        if(url.isLocalFile()){const auto path=QFileInfo(url.toLocalFile()).canonicalFilePath();if(!path.isEmpty())url=QUrl::fromLocalFile(path);}
        return url.adjusted(QUrl::NormalizePathSegments|QUrl::StripTrailingSlash);
    };
    for(auto &url:urls){if(url.scheme()==QLatin1String("desktop"))url=QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+url.path());
        same |= identity(url.adjusted(QUrl::RemoveFilename))==identity(dest);}
    if(experience("AutoNameSameFolderCopies") && !cut && !urls.isEmpty() && same)copyItems(urls,identity(dest));
    else if(m_model)QMetaObject::invokeMethod(m_model,intoFolder?"pasteTo":"paste");
}
bool DesktopExperience::desktopMenu(const QMenu &menu) const {
    // Exact native QAction identity scopes this to this desktop's FolderModel.
    for(auto *a:menu.actions())for(const auto &name:{"cut","copy","rename","restoreFromTrash","emptyTrash"})
        if(a==nativeAction(QLatin1String(name)))return true;
    return false;
}
void DesktopExperience::addItemActions(QMenu &menu,const KFileItemList &items) {
    if(items.isEmpty())return;
    const auto surface=itemSurface(items);
    const bool managedShortcuts=managedDesktopShortcuts(items);
    QList<QUrl> urls;for(const auto &item:items)urls.append(item.localPath().isEmpty()?item.url():QUrl::fromLocalFile(item.localPath()));
    QSet<QString> keys;for(auto *a:menu.actions())keys.insert(commandKey(*a));
    // Newer native Trash-link menus omit clipboard entries. These are still
    // ordinary shortcut files in Winix's A2 profile: reuse the model's exact
    // actions, including their callbacks and enabled/checked states.
    if(!managedShortcuts)for(const auto *name:{"copy","cut"})
        if(!keys.contains(QLatin1String(name)))if(auto *native=nativeAction(QLatin1String(name))) {
            menu.addAction(native);keys.insert(QLatin1String(name));
        }
    const auto add=[&](const char *key,const char *label,std::function<void()> callback)->QAction * {
        if(keys.contains(QLatin1String(key)))return nullptr;
        auto *a=menu.addAction(i18nd("winixdesktop",label));a->setProperty("winixdesktop.command",QLatin1String(key));
        a->setObjectName(QLatin1String(key));connect(a,&QAction::triggered,this,std::move(callback));
        return a;
    };
    const KFileItemListProperties properties(items);
    if(items.first().url().scheme()!=QLatin1String("trash")) {
        // Folder View uses desktop:/ URLs. Local-only service menus must see
        // the same physical file URLs as Explorer. Keep native actions and
        // append only services missing from the original menu.
        KFileItemList localItems=items;
        for(auto &item:localItems)if(!item.localPath().isEmpty())item.setUrl(QUrl::fromLocalFile(item.localPath()));
        auto *services=new KFileItemActions(&menu);services->setItemListProperties(KFileItemListProperties(localItems));
        auto *extra=new QMenu(&menu);services->addActionsTo(extra,KFileItemActions::MenuActionSource::Services);
        const auto identity=[](const QAction *a){return a->objectName()+u'|'+a->text().section(u'\t',0,0).remove(u'&').trimmed().toCaseFolded();};
        const auto merge=[&](auto &&self,QMenu *target,QMenu *source)->void {
            auto *anchor=target->actions().value(0);
            for(auto *action:source->actions())if(!action->isSeparator()) {
                QAction *existing=nullptr;for(auto *candidate:target->actions())if(identity(candidate)==identity(action)){existing=candidate;break;}
                if(!existing)existing=action;
                else if(existing->menu() && action->menu() && existing->menu()!=action->menu())self(self,existing->menu(),action->menu());
                target->insertAction(anchor,existing);
            }
        };
        merge(merge,&menu,extra);
    }
    if(properties.isDirectory() && !keys.contains(QStringLiteral("open with"))) {
        auto *applications=new KFileItemActions(&menu);applications->setItemListProperties(properties);
        applications->insertOpenWithActionsTo(nullptr,&menu,{});
        bool hasMenu=false;for(auto *a:menu.actions())hasMenu |= a->objectName()==QLatin1String("openWith_submenu");
        if(!hasMenu && KAuthorized::authorizeAction(QStringLiteral("openwith"))) {
            auto *with=menu.addMenu(i18nd("winixdesktop","Open with"));with->menuAction()->setObjectName(QStringLiteral("openWith_submenu"));
            auto services=KFileItemActions::associatedApplications({QStringLiteral("inode/directory")});
            const auto preferred=KApplicationTrader::preferredService(QStringLiteral("inode/directory"));
            if(preferred) {
                services.erase(std::remove_if(services.begin(),services.end(),[&](const auto &service){return service->storageId()==preferred->storageId();}),services.end());
                services.prepend(preferred);
            }
            for(const auto &service:services) {
                auto *a=with->addAction(QIcon::fromTheme(service->icon()),service->name().replace(u'&',QStringLiteral("&&")));
                a->setObjectName(QStringLiteral("openwith"));a->setData(QVariant::fromValue(service));
                connect(a,&QAction::triggered,this,[this,service,urls]{auto *job=new KIO::ApplicationLauncherJob(service,this);job->setUrls(urls);job->start();});
            }
            if(!services.isEmpty())with->addSeparator();
            auto *choose=with->addAction(i18ndc("kio6","@action:inmenu Open With","&Other Application…"));choose->setObjectName(QStringLiteral("openwith_browse"));
            connect(choose,&QAction::triggered,this,[this,urls]{auto *job=new KIO::ApplicationLauncherJob(this);job->setUrls(urls);job->start();});
        }
    }
    // Preserve the native default Open callback. Explorer also forwards it from
    // a named entry in Open with, rather than replacing the root with a generic
    // action and losing its default/bold presentation.
    QAction *rootOpen=menu.defaultAction();
    if(rootOpen && rootOpen->menu())rootOpen=nullptr;
    for(auto *a:menu.actions())if(!a->isSeparator() && !a->menu()) {
        const bool application=a->data().canConvert<KService::Ptr>() && a->data().value<KService::Ptr>();
        const bool open=a->text().remove(u'&')==i18nd("kio6","&Open").remove(u'&');
        if(!rootOpen && (application || open))rootOpen=a;
        else if(open && a!=rootOpen)menu.removeAction(a);
    }
    if(surface!=QLatin1String("A12")) {
        const bool explicitOpen=items.size()>1 || items.first().isDir() || surface==QLatin1String("A4") || managedShortcuts;
        if(!rootOpen && explicitOpen)rootOpen=add("open","Open",[this]{if(m_model)QMetaObject::invokeMethod(m_model,"runSelected");});
        if(rootOpen){rootOpen->setProperty("winixdesktop.command",QStringLiteral("open"));menu.setDefaultAction(rootOpen);}
    }
    const auto preferred=KApplicationTrader::preferredService(items.first().mimetype());
    QSet<QString> mimeTypes;for(const auto &item:items)mimeTypes.insert(item.mimetype());
    const bool commonPreferred=preferred && std::all_of(mimeTypes.cbegin(),mimeTypes.cend(),[&](const QString &mimeType){
        const auto service=KApplicationTrader::preferredService(mimeType);return service && service->storageId()==preferred->storageId();});
    if(commonPreferred) {
        if(rootOpen && !rootOpen->data().canConvert<KService::Ptr>() && !rootOpen->icon().isNull())rootOpen->setData(QVariant::fromValue(preferred));
        // KIO's shared-default entry for mixed MIME types has an icon and a
        // launch callback, but no service data or stable action name.
        for(auto *a:menu.actions()) {
            if(a->isSeparator())break;
            if(a!=rootOpen && a->objectName().isEmpty() && !a->icon().isNull() && !a->menu() && !a->data().isValid())a->setData(QVariant::fromValue(preferred));
        }
    }
    QList<QAction *> applications;QMenu *openWith=nullptr;
    for(auto *a:menu.actions()) {
        if(a->objectName()==QLatin1String("openWith_submenu"))openWith=a->menu();
        else if(a->data().canConvert<KService::Ptr>() && a->data().value<KService::Ptr>())applications.append(a);
    }
    if(!applications.isEmpty()) {
        if(!openWith){openWith=new QMenu(i18nd("winixdesktop","Open with"),&menu);openWith->menuAction()->setObjectName(QStringLiteral("openWith_submenu"));menu.addMenu(openWith);}
        auto *first=openWith->actions().value(0);
        for(auto *a:applications){
            if(a==rootOpen) {
                auto *entry=new QAction(a->icon(),a->text(),openWith);entry->setObjectName(QStringLiteral("openwith"));entry->setData(a->data());entry->setEnabled(a->isEnabled());
                connect(entry,&QAction::triggered,a,&QAction::trigger);connect(a,&QAction::changed,entry,[entry,a]{entry->setEnabled(a->isEnabled());});a=entry;
            } else menu.removeAction(a);
            a->setText(a->data().value<KService::Ptr>()->name().replace(u'&',QStringLiteral("&&")));a->setProperty("winixdesktop.showIcon",true);openWith->insertAction(first,a);
        }
    }
    if(openWith) {
        const auto markApplications=[openWith]{for(auto *a:openWith->actions())
            if(a->data().canConvert<KService::Ptr>() && a->data().value<KService::Ptr>())a->setProperty("winixdesktop.showIcon",true);};
        markApplications();connect(openWith,&QMenu::aboutToShow,openWith,markApplications);
    }
    add("copy path","Copy as path",[items] {
        QStringList paths;for(const auto &item:items){QString path=item.localPath();if(path.isEmpty())path=item.url().toDisplayString();paths.append(u'"'+path+u'"');}
        QApplication::clipboard()->setText(paths.join(u'\n'));
    });
    const bool trash=items.first().url().scheme()==QLatin1String("trash");
    if(trash)if(auto *source=nativeAction(QStringLiteral("cut"))) {
        menu.removeAction(source);keys.remove(QStringLiteral("cut"));
        // Older Plasma hides Cut for Trash; newer Plasma exposes it but exports
        // physical URLs which a native paste moves without removing trashinfo.
        // Preserve the native encoder/callback, then keep both URI formats on
        // the trash worker so KIO completes the move and its metadata cleanup.
        const bool nativeCut=source->isVisible();
        const QPointer<QAction> encoder=nativeCut?source:nativeAction(QStringLiteral("copy"));
        if(auto *cut=add("cut","Cut",[items,encoder]{
            if(!encoder || !encoder->isEnabled())return;
            encoder->trigger();const auto *original=QApplication::clipboard()->mimeData();if(!original)return;
            auto *mime=new QMimeData;for(const auto &format:original->formats())
                if(format!=QLatin1String("text/uri-list") && format!=QLatin1String("application/x-kde4-urilist")
                    && format!=QLatin1String("application/vnd.portal.filetransfer"))mime->setData(format,original->data(format));
            // Copy exports physical/portal URLs. A move must address trash:/
            // through KIO so its worker also removes the matching trashinfo.
            QList<QUrl> trashUrls;for(const auto &item:items)trashUrls.append(item.url());
            KUrlMimeData::setUrls(trashUrls,trashUrls,mime);
            KIO::setClipboardDataCut(mime,true);QApplication::clipboard()->setMimeData(mime);
        })) {
            const bool movable=properties.supportsMoving();
            const auto sync=[cut,encoder,movable]{cut->setEnabled(movable && encoder && encoder->isEnabled());};
            sync();if(encoder)connect(encoder,&QAction::changed,cut,sync);
        }
    }
    if(properties.supportsDeleting()) {
        for(auto *a:menu.actions())if(a==nativeAction(QStringLiteral("remove"))){menu.removeAction(a);keys.remove(QStringLiteral("movetotrash"));}
        const auto nativeCommand=[&](const char *key,const char *label,const QString &name) {
            auto *source=nativeAction(name);if(!source)return;
            if(auto *a=add(key,label,[target=QPointer<QAction>(source)]{if(target && target->isEnabled())target->trigger();})) {
                a->setEnabled(source->isEnabled());connect(source,&QAction::changed,a,[a,source]{a->setEnabled(source->isEnabled());});
            }
        };
        if(!trash && properties.supportsMoving())nativeCommand("movetotrash","Move to Recycle Bin",QStringLiteral("trash"));
        // The native permanent-delete action removes the selected .desktop
        // entries, preserving KDE's permissions and confirmation preferences.
        nativeCommand(managedShortcuts?"hide":"deletefile",managedShortcuts?"Hide":"Delete Permanently",QStringLiteral("del"));
    }
    if(!trash && properties.supportsReading() && KFileItem(directory()).isWritable()) {
        if(auto *duplicate=add("duplicate","Duplicate",[this,urls]{copyItems(urls,directory());}))duplicate->setEnabled(properties.supportsWriting());
        if(surface!=QLatin1String("A4") && directory().isLocalFile() && std::all_of(urls.cbegin(),urls.cend(),[](const QUrl &url){return url.isLocalFile();}))
            add("shortcut","Create shortcut",[this,urls]{createShortcuts(urls,directory());});
    }
    if((surface==QLatin1String("A3") || surface==QLatin1String("A4") || surface==QLatin1String("A6")) && KAuthorized::authorizeAction(QStringLiteral("shell_access"))) {
        const auto path=items.size()==1 && items.first().isDir()?items.first().localPath():directory().toLocalFile();
        if(!path.isEmpty())add("open terminal","Open in Terminal",[path]{auto *job=new KTerminalLauncherJob(QString{});job->setWorkingDirectory(path);job->start();});
    }
    if(properties.isDirectory()) {
        auto manager=QStandardPaths::findExecutable(QStringLiteral("winix-explorer"));
        if(manager.isEmpty())manager=QStandardPaths::findExecutable(QStringLiteral("dolphin"));
        if(!manager.isEmpty()) {
            const auto launch=[this,manager,urls](const QStringList &options){
                const bool dolphin=QFileInfo(manager).fileName()==QLatin1String("dolphin");
                const auto start=[this,manager,urls,dolphin](QStringList arguments){
                    for(const auto &url:urls)arguments.append(url.toString(QUrl::FullyEncoded));
                    auto *job=new KIO::CommandLauncherJob(manager,arguments,this);job->setDesktopName(dolphin?QStringLiteral("org.kde.dolphin"):QStringLiteral("org.winix.Explorer"));
                    if(m_view)KJobWindows::setWindow(job,m_view->window());job->start();
                };
                if(options.isEmpty()) {
                    const auto bus=QDBusConnection::sessionBus();
                    const QString base=dolphin?QStringLiteral("org.kde.dolphin"):QStringLiteral("org.winix.winixexplorer");
                    const auto services=bus.interface()?bus.interface()->registeredServiceNames().value():QStringList{};
                    for(const auto &service:services)if(service.startsWith(base+u'-') || service.startsWith(base+QStringLiteral(".kdbus-"))) {
                        const QString path=dolphin?QStringLiteral("/dolphin/Dolphin_1"):QStringLiteral("/winixexplorer/WinixExplorer_1");
                        const QString interface=dolphin?QStringLiteral("org.kde.dolphin.MainWindow"):QStringLiteral("org.winix.Explorer.MainWindow");
                        auto request=QDBusMessage::createMethodCall(service,path,interface,QStringLiteral("openDirectories"));
                        QStringList locations;for(const auto &url:urls)locations.append(url.toString(QUrl::FullyEncoded));request<<locations<<false;
                        auto *watcher=new QDBusPendingCallWatcher(bus.asyncCall(request),this);
                        connect(watcher,&QDBusPendingCallWatcher::finished,this,[watcher,start,bus,service,path,interface]{
                            const QDBusPendingReply<> reply=*watcher;watcher->deleteLater();
                            if(reply.isError())start({QStringLiteral("--new-window")});
                            else {auto activate=QDBusMessage::createMethodCall(service,path,interface,QStringLiteral("activateWindow"));activate<<QString{};bus.asyncCall(activate);}
                        });
                        return;
                    }
                    start({QStringLiteral("--new-window")});return;
                }
                start(options);
            };
            if(items.size()==1) {
                add("open tab","Open in New Tab",[launch]{launch({});});
                add("open window","Open in New Window",[launch]{launch({QStringLiteral("--new-window")});});
                add("open split view","Open in Split View",[launch]{launch({QStringLiteral("--new-window"),QStringLiteral("--split")});});
            } else add("open tabs","Open in New Tabs",[launch]{launch({});});
        }
    }
    if(itemSurface(items)==QLatin1String("C4"))if(auto service=KService::serviceByDesktopName(QStringLiteral("kcm_trash")))
        add("configure trash","Configure Recycle Bin…",[service]{auto *job=new KIO::ApplicationLauncherJob(service);job->start();});
    if(!trash && items.size()==1 && items.first().isDir())
        add("pin","Pin to Places",[this,items]{for(const auto &item:items){const auto url=item.localPath().isEmpty()?item.url():QUrl::fromLocalFile(item.localPath());
            bool exists=false;for(int row=0;row<m_places->rowCount();++row)exists |= m_places->url(m_places->index(row,0))==url;
            if(!exists)m_places->addPlace(item.text(),url,item.iconName());}});
    if(surface==QLatin1String("A3") && items.size()==1 && !items.first().localPath().isEmpty()) {
        const auto url=QUrl::fromLocalFile(items.first().localPath());
        const auto bus=QDBusConnection::sessionBus();
        if(bus.interface() && bus.interface()->isServiceRegistered(QStringLiteral("org.kde.ActivityManager")).value())
            add("start","Pin to Start",[this,bus,url]{
                auto request=QDBusMessage::createMethodCall(QStringLiteral("org.kde.ActivityManager"),QStringLiteral("/ActivityManager/Resources/Linking"),
                    QStringLiteral("org.kde.ActivityManager.ResourcesLinking"),QStringLiteral("LinkResourceToActivity"));
                request<<QStringLiteral("org.kde.plasma.favorites.documents")<<url.toString()<<QStringLiteral(":current");
                auto *watcher=new QDBusPendingCallWatcher(bus.asyncCall(request),this);
                connect(watcher,&QDBusPendingCallWatcher::finished,this,[watcher]{const QDBusPendingReply<> reply=*watcher;watcher->deleteLater();
                    if(reply.isError())QMessageBox::warning(nullptr,i18nd("winixdesktop","Pin to Start"),reply.error().message());});
            });
        if(QFileInfo(items.first().localPath()).permission(QFile::ReadUser|QFile::WriteUser)
            && KPluginMetaData::findPluginById(QStringLiteral("kf6/propertiesdialog"),QStringLiteral("sambausershareplugin")).isValid())
            add("give access to","Give access to",[url]{auto *dialog=new KPropertiesDialog(url);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->showFileSharingPage();dialog->show();});
    }
    if(managedShortcuts && items.size()==1 && items.first().isDesktopFile() && KDesktopFile(items.first().localPath()).readType()==QLatin1String("Application")) {
        const auto bus=QDBusConnection::sessionBus();
        const auto rebuild=QStandardPaths::findExecutable(QStringLiteral("kbuildsycoca6"));
        if(!rebuild.isEmpty() && bus.interface() && bus.interface()->isServiceRegistered(QStringLiteral("org.kde.ActivityManager")).value())
            add("start","Pin to Start",[this,bus,rebuild,item=items.first()] {
                QFile source(item.localPath());if(!source.open(QIODevice::ReadOnly))return;const auto bytes=source.readAll();
                const auto id=QStringLiteral("org.winix.desktop-pin-")+QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())+QStringLiteral(".desktop");
                const auto directory=QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)+QStringLiteral("/applications");
                if(!QDir().mkpath(directory))return;
                QSaveFile output(directory+u'/'+id);
                if(!output.open(QIODevice::WriteOnly) || output.write(bytes)!=bytes.size() || !output.commit()) {
                    QMessageBox::warning(nullptr,i18nd("winixdesktop","Pin to Start"),output.errorString());return;
                }
                KDesktopFile entry(directory+u'/'+id);entry.desktopGroup().writeEntry("NoDisplay",true);entry.sync();
                auto *process=new QProcess(this);
                connect(process,&QProcess::finished,this,[this,process,bus,id](int code,QProcess::ExitStatus status){
                    process->deleteLater();
                    if(code || status!=QProcess::NormalExit){QMessageBox::warning(nullptr,i18nd("winixdesktop","Pin to Start"),i18nd("winixdesktop","Could not refresh the application menu."));return;}
                    auto *ready=new QTimer(this);ready->setInterval(50);
                    connect(ready,&QTimer::timeout,this,[this,ready,bus,id,attempts=0]()mutable {
                        if(KService::serviceByStorageId(id)) {
                            ready->stop();ready->deleteLater();
                            auto request=QDBusMessage::createMethodCall(QStringLiteral("org.kde.ActivityManager"),QStringLiteral("/ActivityManager/Resources/Linking"),
                                QStringLiteral("org.kde.ActivityManager.ResourcesLinking"),QStringLiteral("LinkResourceToActivity"));
                            request<<QStringLiteral("org.kde.plasma.favorites.applications")<<QStringLiteral("applications:")+id<<QStringLiteral(":current");
                            auto *watcher=new QDBusPendingCallWatcher(bus.asyncCall(request),this);
                            connect(watcher,&QDBusPendingCallWatcher::finished,this,[watcher]{const QDBusPendingReply<> reply=*watcher;watcher->deleteLater();
                                if(reply.isError())QMessageBox::warning(nullptr,i18nd("winixdesktop","Pin to Start"),reply.error().message());});
                        } else if(++attempts>=100){ready->stop();ready->deleteLater();QMessageBox::warning(nullptr,i18nd("winixdesktop","Pin to Start"),i18nd("winixdesktop","The application menu did not load the new shortcut."));}
                    });ready->start();
                });
                process->start(rebuild,{QStringLiteral("--noincremental")});
            });
    }
    if(itemSurface(items)==QLatin1String("B12"))if(auto service=KService::serviceByDesktopName(QStringLiteral("org.kde.partitionmanager")))
        add("open kde partition manager","Open KDE Partition Manager",[service]{auto *job=new KIO::ApplicationLauncherJob(service);job->start();});
    const auto about=surface==QLatin1String("B12")?KService::serviceByDesktopName(QStringLiteral("kcm_about-distro")):KService::Ptr{};
    if(about || surface==QLatin1String("C4")) {
        // Match the virtual location's Properties command from Explorer while
        // retaining Plasma's original desktop-entry editor as a separate action.
        for(auto *a:menu.actions())if(commandKey(*a)==QLatin1String("properties")) {
            a->setProperty("winixdesktop.command",QStringLiteral("shortcut properties"));
            a->setText(i18nd("winixdesktop","Shortcut properties"));
        }
        keys.remove(QStringLiteral("properties"));
        if(about)add("properties","Properties",[about]{auto *job=new KIO::ApplicationLauncherJob(about);job->start();});
        else add("properties","Properties",[]{auto *dialog=new KPropertiesDialog(QUrl(QStringLiteral("trash:/")));dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->show();});
    }
}
void DesktopExperience::createShortcuts(const QList<QUrl> &urls,const QUrl &destination) {
    if(!destination.isLocalFile() || !QFileInfo(destination.toLocalFile()).isWritable())return;
    for(const auto &url:urls) {
        if(!url.isLocalFile())continue;
        auto *temporary=new QTemporaryFile(this);
        if(!temporary->open()){delete temporary;continue;}
        KFileItem item(url);
        KDesktopFile file(temporary->fileName());auto group=file.desktopGroup();
        group.writeEntry("Type","Link");group.writeEntry("Name",item.name());group.writeEntry("URL",url.toString(QUrl::FullyEncoded));group.writeEntry("Icon",item.iconName());file.sync();
        auto *creation=new DefaultItemCreation(destination,item.name()+QStringLiteral(".desktop"),temporary->fileName(),this);
        temporary->setParent(creation);creation->completed=[](const QUrl &){};
        creation->failed=[](const QString &error){QMessageBox::warning(nullptr,i18nd("winixdesktop","Create shortcut"),error);};
        creation->start();
    }
}
void DesktopExperience::prepareDrop(KIO::DropJob *job,QMimeData *mime,int x,int y) {
    m_dropJob=job;m_dropUrls=KUrlMimeData::urlsFromMimeData(mime,KUrlMimeData::PreferLocalUrls);m_dropDirectory=directory();
    auto *grid=m_view?m_view->property("view").value<QObject *>():nullptr;
    auto *content=grid?qobject_cast<QQuickItem *>(grid->property("contentItem").value<QObject *>()):nullptr;
    if(content)for(auto *item:content->childItems())if(item->property("isDir").toBool() && item->contains(item->mapFromItem(m_view,QPointF(x,y)))) {
        int row=-1;auto *positioner=grid->property("model").value<QObject *>();
        if(positioner && QMetaObject::invokeMethod(positioner,"map",Q_RETURN_ARG(int,row),Q_ARG(int,item->property("index").toInt()))) {
            auto *model=qobject_cast<QAbstractItemModel *>(m_model);const auto url=model->data(model->index(row,0),model->roleNames().key("url",-1)).toUrl();
            if(url.isLocalFile())m_dropDirectory=url;
            else if(url.scheme()==QLatin1String("desktop"))m_dropDirectory=QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)+url.path());
        }
    }
}
QObject *DesktopExperience::delegateModel(QQuickItem *item) {
    if(!item)return nullptr;
    if(item->property("display").isValid() && item->property("decoration").isValid()
        && item->property("isDir").isValid())return item;
    QQmlExpression expression(qmlContext(item),item,QStringLiteral("model"));
    return expression.evaluate().value<QObject *>();
}
QString DesktopExperience::itemName(QQuickItem *item) const {
    return FolderViewBridge::displayName(m_view,item);
}
QQuickItem *DesktopExperience::delegateImplementation(QQuickItem *item) const {return FolderViewBridge::delegateImplementation(item);}
QQuickItem *DesktopExperience::delegateFrame(QQuickItem *item) const {return FolderViewBridge::delegateFrame(item);}
bool DesktopExperience::plainFolderIcon(const QVariant &value) {
    const auto icon=value.value<QIcon>();return icon.name()==QLatin1String("inode-directory") || icon.name()==QLatin1String("folder") || icon.name().startsWith(QLatin1String("folder-"));
}
QIcon DesktopExperience::folderIcon() const {return QIcon(QStringLiteral(":/winixdesktop/icons/folder.svg"));}
void DesktopExperience::track(QObject *source,QObject *decoration) {
    if(source && decoration)connect(source,&QObject::destroyed,decoration,&QObject::deleteLater);
}
#ifdef WINIX_DESKTOP_DIAGNOSTICS
QVariantMap DesktopExperience::operationState() const {
    QStringList urls;for(const auto &url:m_dropUrls)urls.append(url.toString());
    return {{"dropDirectory",m_dropDirectory},{"dropSources",urls},{"directory",directory()},
        {"dropWritable",QFileInfo(m_dropDirectory.toLocalFile()).isWritable()},{"dropJob",!m_dropJob.isNull()},
        {"ownEditor",m_editor && m_view && m_view->property("editor").value<QObject *>()==m_editor},{"nativeNaming",m_nativeNaming},
        {"lastRenameSource",property("winixdesktop.lastRenameSource")},{"lastRenameDestination",property("winixdesktop.lastRenameDestination")},{"lastRenameJob",property("winixdesktop.lastRenameJob")}};
}
#endif
bool DesktopExperience::prepareMenu(QMenu &menu,bool showing) {
    // Plasma finalizes its application/widget actions between DropMenu's
    // native-surface polish and the actual show. Integrate after that step.
    if(menu.inherits("KIO::DropMenu") && !showing) {
        if(m_dropJob && !menu.property("winixdesktop.dropHook").toBool()) {
            menu.setProperty("winixdesktop.dropHook",true);
            connect(&menu,&QMenu::aboutToShow,this,[this,&menu]{if(prepareMenu(menu,true))Q_EMIT menuReady(&menu);},Qt::SingleShotConnection);
        }
        return false;
    }
    if(menu.property("winixdesktop.surface").isValid())return menu.property("winixdesktop.experienceOwner").value<quintptr>()==quintptr(this);
    if(m_dropJob && menu.inherits("KIO::DropMenu")) {
        for(auto *a:menu.actions())if(commandKey(*a)==QLatin1String("link here"))
            a->setToolTip(i18nd("winixdesktop","Create a filesystem symbolic link to each original item."));
        if(m_dropDirectory.isLocalFile() && QFileInfo(m_dropDirectory.toLocalFile()).isWritable()
            && std::all_of(m_dropUrls.cbegin(),m_dropUrls.cend(),[](const QUrl &url){return url.isLocalFile();})) {
            QList<QAction *> extras;
            for(auto *a:menu.actions())if(!a->isSeparator() && a->data().metaType()!=QMetaType::fromType<Qt::DropAction>()
                && a->icon().name()!=QLatin1String("process-stop"))extras.append(a);
            auto *shortcut=new QAction(i18nd("winixdesktop","Create shortcut here"),&menu);
            shortcut->setProperty("winixdesktop.command",QStringLiteral("create shortcuts here"));
            shortcut->setToolTip(i18nd("winixdesktop","Create a desktop shortcut (.desktop) to each original item."));
            connect(shortcut,&QAction::triggered,this,[this,urls=m_dropUrls,dest=m_dropDirectory]{createShortcuts(urls,dest);});
            extras.append(shortcut);m_dropJob->setApplicationActions(extras);
            // DropJob registers a newly created automatic popup after popup()
            // returns, so the current menu may not yet be in its update set.
            menu.addAction(shortcut);
        }
        arrangeItemMenu(menu,QStringLiteral("F1"));return true;
    }
    if(!desktopMenu(menu))return false;
    const auto items=selectedItems();
    if(items.isEmpty())return false;
    addItemActions(menu,items);
    arrangeItemMenu(menu,itemSurface(items),managedDesktopShortcuts(items));
    return true;
}
void DesktopExperience::editorCommand(const QString &command) {
    auto *editor=m_bridge?m_bridge->property("textEditor").value<QObject *>():nullptr;
    if(!editor)return;
    QQmlExpression expression(qmlContext(editor),editor,QStringLiteral("(function() { %1 })()").arg(command));
    expression.evaluate();
}
void DesktopExperience::showEditorMenu(qreal x,qreal y) {
    auto *menu=new QMenu;
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto add=[&](const char *key,const char *label,const QString &code){auto *a=menu->addAction(i18nd("winixdesktop",label));
        a->setProperty("winixdesktop.command",QLatin1String(key));connect(a,&QAction::triggered,this,[this,code]{editorCommand(code);});};
    add("undo","Undo",QStringLiteral("undo()"));add("redo","Redo",QStringLiteral("redo()"));menu->addSeparator();
    add("copy","Copy",QStringLiteral("copy()"));add("cut","Cut",QStringLiteral("cut()"));
    add("paste","Paste",QStringLiteral("paste()"));add("delete","Delete",QStringLiteral("remove(selectionStart,selectionEnd)"));add("clear","Clear",QStringLiteral("clear()"));menu->addSeparator();
    add("select all","Select All",QStringLiteral("selectAll()"));
    auto *editor=m_bridge?m_bridge->property("textEditor").value<QObject *>():nullptr;
    if(editor)for(auto *a:menu->actions()) {
        const auto key=commandKey(*a);
        const bool selected=!editor->property("selectedText").toString().isEmpty();
        const bool writable=!editor->property("readOnly").toBool();
        if(key==QLatin1String("undo"))a->setEnabled(writable && editor->property("canUndo").toBool());
        else if(key==QLatin1String("redo"))a->setEnabled(writable && editor->property("canRedo").toBool());
        else if(key==QLatin1String("copy"))a->setEnabled(selected);
        else if(key==QLatin1String("cut") || key==QLatin1String("delete"))a->setEnabled(selected && writable);
        else if(key==QLatin1String("paste"))a->setEnabled(writable && editor->property("canPaste").toBool());
        else if(key==QLatin1String("clear"))a->setEnabled(writable && !editor->property("text").toString().isEmpty());
        else if(key==QLatin1String("select all"))a->setEnabled(!editor->property("text").toString().isEmpty());
    }
    menu->setProperty("winixdesktop.surface",QStringLiteral("A14"));Q_EMIT menuReady(menu);
    menu->winId();
    if(menu->windowHandle() && m_view)menu->windowHandle()->setTransientParent(m_view->window());
    connect(menu,&QMenu::aboutToHide,this,&DesktopExperience::focusForNaming);
    menu->popup(QPoint(qRound(x),qRound(y)));
}
bool DesktopExperience::input(QObject *object,QEvent *event) {
    if(auto *menu=qobject_cast<QMenu *>(object);menu && menu->property("winixdesktop.experienceOwner").value<quintptr>()==quintptr(this)) {
        if(event->type()==QEvent::MouseButtonRelease || (event->type()==QEvent::KeyPress
            && (static_cast<QKeyEvent *>(event)->key()==Qt::Key_Return || static_cast<QKeyEvent *>(event)->key()==Qt::Key_Enter || static_cast<QKeyEvent *>(event)->key()==Qt::Key_Escape)))captureActivation(menu->windowHandle());
        return false;
    }
    if(!m_view || object!=m_view->window())return false;
    auto *window=m_view->window();
    auto *focus=window->activeFocusItem();
    bool inView=false;for(auto *item=focus;item;item=item->parentItem())if(item==m_view){inView=true;break;}
    if((event->type()==QEvent::KeyPress || event->type()==QEvent::ShortcutOverride) && inView) {
        auto *key=static_cast<QKeyEvent *>(event);
        const bool editor=m_view->property("editor").value<QObject *>() && m_view->property("editor").value<QObject *>()->property("visible").toBool();
        if(editor && (key->key()==Qt::Key_Return || key->key()==Qt::Key_Enter || key->key()==Qt::Key_Escape)) {
            key->accept();
            if(event->type()==QEvent::KeyPress) {
                auto *naming=m_view->property("editor").value<QObject *>();
                if(key->key()==Qt::Key_Escape)FolderViewBridge::clearNamingTarget(naming);
                else QMetaObject::invokeMethod(naming,"commit");
            }
            return true;
        }
        const bool create=key->key()==Qt::Key_N && key->modifiers()==(Qt::ControlModifier|Qt::ShiftModifier) && inlineNaming() && !editor;
        const bool pasteKey=key->matches(QKeySequence::Paste) && !editor;
        if(create || pasteKey) {
            key->accept();if(event->type()==QEvent::KeyPress){if(create){captureActivation(window);newMenu(directory())->createDirectory();}else if(auto *a=nativeAction(QStringLiteral("paste"));a && a->isEnabled())paste();}
            return true;
        }
        if(key->key()==Qt::Key_F2 && !editor && key->modifiers()==Qt::NoModifier) {
            if(event->type()==QEvent::ShortcutOverride && selectedItems().size()>1){key->accept();return true;}
            if(event->type()==QEvent::KeyPress){captureActivation(window);if(renameSelection()){key->accept();return true;}}
        }
    }
    if((event->type()==QEvent::MouseButtonDblClick || event->type()==QEvent::MouseButtonPress || event->type()==QEvent::MouseButtonRelease) && experience("AltDoubleClickProperties")) {
        auto *mouse=static_cast<QMouseEvent *>(event);
        if(mouse->button()!=Qt::LeftButton || mouse->modifiers()!=Qt::AltModifier)return false;
        auto *grid=m_view->property("view").value<QObject *>();
        auto *content=grid?qobject_cast<QQuickItem *>(grid->property("contentItem").value<QObject *>()):nullptr;
        if(content)for(auto *item:content->childItems())if(item->property("index").isValid() && !item->property("blank").toBool()
            && item->contains(item->mapFromScene(mouse->position()))) {
            if(event->type()!=QEvent::MouseButtonDblClick){mouse->accept();return true;}
            int row=-1;auto *positioner=grid->property("model").value<QObject *>();
            if(!positioner || !QMetaObject::invokeMethod(positioner,"map",Q_RETURN_ARG(int,row),Q_ARG(int,item->property("index").toInt())))return false;
            auto *model=qobject_cast<QAbstractItemModel *>(m_model);
            const auto url=model->data(model->index(row,0),model->roleNames().key("url",-1)).toUrl();
            if(!url.isEmpty()){auto *dialog=new KPropertiesDialog(url);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->show();mouse->accept();return true;}
        }
    }
    return false;
}
}
