// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "coreexport.h"
#include <QAction>
#include <QMenu>
#include <QPointer>
#include <QUrl>
#include <QJsonArray>
#include <functional>
namespace WinixDesktop {
struct NativeActions {
    QAction *view = nullptr;
    QAction *paste = nullptr;
    QAction *undo = nullptr;
    QAction *create = nullptr;
    QAction *personalise = nullptr;
    QAction *edit = nullptr;
    QUrl directory;
    bool terminalAllowed = true;
    bool displayAllowed = true;
    QAction *showDesktopIcons = nullptr;
    QAction *refresh = nullptr;
};
class WINIX_DESKTOP_CORE_EXPORT MenuBuilder : public QObject {
    Q_OBJECT
public:
    explicit MenuBuilder(QObject *parent = nullptr);
    QList<QAction *> build(const NativeActions &native);
    QMenu *viewMenu() { return &m_view; }
    QMenu *newMenu() { return &m_new; }
    QMenu *sortMenu() const { return m_sort.menu(); }
    QAction *action(const QString &id) const;
    static QJsonArray inventory(const QList<QAction *> &actions);
    static void bind(QAction &proxy, QAction *native, const QString &label);
    std::function<void(const QUrl &,const QString &,const QString &)> createTemplate;
Q_SIGNALS:
    void openTerminal(const QUrl &directory);
    void displaySettings();
private:
    QAction *shared(QMenu &menu, QAction *native);
    void buildView(QAction *native, QAction *showDesktopIcons);
    void buildNew(QAction *native, const QUrl &directory);
    QMenu m_view, m_new;
    QAction m_viewAction, m_sort, m_refresh, m_paste, m_undo, m_terminal, m_create, m_display, m_personalise, m_edit;
    QList<QAction *> m_separators;
    QUrl m_directory;
};
}
