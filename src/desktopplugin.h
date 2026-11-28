// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "menubuilder.h"
#include "menustyle.h"
#include "desktopexperience.h"
#include <plasma/containmentactions.h>
#include <QHash>
#include <QPointer>
#include <QMimeData>
#include <memory>
#include <QTimer>
#include <KConfigWatcher>
class QQuickItem;
namespace WinixDesktop {
class DesktopPlugin final : public Plasma::ContainmentActions {
    Q_OBJECT
public:
    DesktopPlugin(QObject *parent, const QVariantList &args);
    ~DesktopPlugin() override;
    QList<QAction *> contextualActions() override;
    void restore(const KConfigGroup &) override;
    // Compiled out of release builds; additionally requires explicit runtime opt-in.
#ifdef WINIX_DESKTOP_DIAGNOSTICS
    Q_INVOKABLE QString inspect();
    Q_INVOKABLE QString nativeActions();
    Q_INVOKABLE QString dialogs();
    Q_INVOKABLE QString desktopViewState();
    Q_INVOKABLE QString experienceState();
    Q_INVOKABLE bool selectTestItems(const QString &names);
    Q_INVOKABLE bool showItemMenu();
    Q_INVOKABLE bool triggerItemCommand(const QString &command);
    Q_INVOKABLE bool startTestCreation(int index);
    Q_INVOKABLE bool setTestEditorText(const QString &text);
    Q_INVOKABLE bool setTestDirectory(const QString &url);
    Q_INVOKABLE QString testClipboardText();
    Q_INVOKABLE bool setTestAutoUpdate(bool enabled);
    Q_INVOKABLE bool setTestSort(int mode);
    Q_INVOKABLE bool moveTestIcon(int from, int to);
    Q_INVOKABLE bool showMenu(int x, int y);
    Q_INVOKABLE bool activate(const QString &id);
    Q_INVOKABLE bool capture(const QString &path, const QString &id);
    Q_INVOKABLE bool captureTestMenuTree(const QString &directory);
    Q_INVOKABLE bool testEditorMenu(bool show);
    Q_INVOKABLE bool showTestDropMenu(const QString &source,const QString &destination);
    Q_INVOKABLE bool createTestItem(int index, const QString &name);
    Q_INVOKABLE void closeMenu();
    Q_INVOKABLE bool confirmTestItem(const QString &name);
#endif
protected:
    bool eventFilter(QObject *, QEvent *) override;
private:
    void prepare(QMenu &menu);
    QQuickItem *desktopFolderView();
    QObject *desktopFolderModel();
    QAction *desktopRefreshAction();
    void refreshTrashIcon();
    bool applyInitialIconSize();
    bool applyIconVisibility(bool visible);
    void checkInitialIconLayout();
    bool applyInitialIconLayout();
    MenuBuilder m_builder;
    MenuStyle m_style;
    DesktopExperience m_experience;
    struct MenuState {
        QPointer<QMenu> menu;
        QPointer<QStyle> style;
        QFont font;
        bool localStyle=false, localFont=false, translucent=false,toolTipsVisible=false;
    };
    QHash<QMenu *,MenuState> m_menus;
    QPointer<QMenu> m_rootMenu;
    QAction m_showIcons;
    QAction m_emptyTrash,m_trashProperties,m_trashSeparator1,m_trashSeparator2;
    QPointer<QQuickItem> m_iconsView;
    QPointer<QQuickItem> m_hiddenInput;
    QTimer m_iconsRetry;
    QMetaObject::Connection m_readyConnection;
    bool m_iconsVisible=true;
    int m_visibilityAttempts=0;
    KConfigWatcher::Ptr m_layoutWatcher;
    QTimer m_layoutRetry;
    QString m_layoutRequest;
    int m_layoutAttempts=0;
    bool m_layoutPrimed=false;
};
}
