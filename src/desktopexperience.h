// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "desktopnewfilemenu.h"
#include <KFileItem>
#include <QPointer>
#include <QQuickItem>
#include <QTimer>
class QMimeData;
class KFilePlacesModel;
class QDialog;
namespace KIO {class DropJob;}
namespace WinixDesktop {
class DesktopExperience final:public QObject {
    Q_OBJECT
public:
    explicit DesktopExperience(QObject *parent=nullptr);
    ~DesktopExperience() override;
    bool attach(QQuickItem *view);
    bool prepareMenu(QMenu &menu,bool showing);
    bool input(QObject *object,QEvent *event);
    DesktopNewFileMenu *newMenu(const QUrl &directory);
    void createTemplate(const QUrl &directory,const QString &extension,const QString &name);
    KFileItemList selectedItems() const;
    QAction *nativeAction(const QString &name) const;
    QObject *bridge() const {return m_bridge;}
#ifdef WINIX_DESKTOP_DIAGNOSTICS
    QVariantMap operationState() const;
#endif
    Q_INVOKABLE void showEditorMenu(qreal x,qreal y);
    Q_INVOKABLE QObject *delegateModel(QQuickItem *item);
    Q_INVOKABLE QString itemName(QQuickItem *item) const;
    Q_INVOKABLE QQuickItem *delegateImplementation(QQuickItem *item) const;
    Q_INVOKABLE QQuickItem *delegateFrame(QQuickItem *item) const;
    Q_INVOKABLE bool plainFolderIcon(const QVariant &icon);
    Q_INVOKABLE QIcon folderIcon() const;
    Q_INVOKABLE void track(QObject *source,QObject *decoration);
    Q_INVOKABLE void commitNaming(QObject *editor);
Q_SIGNALS:
    void menuReady(QMenu *menu);
private:
    void paste(bool intoFolder=false);
    void copyItems(const QList<QUrl> &urls,const QUrl &directory);
    void nameCreated(const QUrl &url);
    QUrl directory() const;
    bool desktopMenu(const QMenu &menu) const;
    void addItemActions(QMenu &menu,const KFileItemList &items);
    void createShortcuts(const QList<QUrl> &urls,const QUrl &destination);
    void editorCommand(const QString &command);
    bool renameSelection();
    void captureActivation(QWindow *window);
    void activateNaming();
    QPointer<QQuickItem> m_view;
    QPointer<QObject> m_model,m_bridge;
    QPointer<QQuickItem> m_editor,m_originalEditor;
    QPointer<QDialog> m_batchRename;
    DesktopNewFileMenu m_new;
    QList<QMetaObject::Connection> m_connections;
    QTimer m_naming;
    QList<QUrl> m_toName;
    int m_namingAttempts=0;
    QPointer<KIO::DropJob> m_dropJob;
    QList<QUrl> m_dropUrls;
    QUrl m_dropDirectory;
    KFilePlacesModel *m_places=nullptr;
    QString m_activationToken;
    quint32 m_activationSerial=0;
    bool m_tokenPending=false,m_focusRequested=false;
    bool m_nativeNaming=false;
private Q_SLOTS:
    void prepareDrop(KIO::DropJob *job,QMimeData *mime,int x,int y);
    void focusForNaming();
    void renameRequested();
};
}
