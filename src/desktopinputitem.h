// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QQuickItem>
#include <QPointer>
namespace WinixDesktop {
// Folder View owns its background mouse area. Keep right-click access when
// that view is hidden, within the same layer below desktop widgets.
class DesktopInputItem final : public QQuickItem {
public:
    DesktopInputItem(QQuickItem *folderView, QObject *containmentItem);
protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
private:
    QPointer<QObject> m_containmentItem;
};
}
