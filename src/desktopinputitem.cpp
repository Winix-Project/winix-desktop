// SPDX-License-Identifier: GPL-2.0-or-later
#include "desktopinputitem.h"
#include <QMouseEvent>
namespace WinixDesktop {
DesktopInputItem::DesktopInputItem(QQuickItem *folderView,QObject *containmentItem)
    :QQuickItem(folderView->parentItem()),m_containmentItem(containmentItem) {
    setObjectName(QStringLiteral("winixdesktop-hidden-icons-input"));
    setAcceptedMouseButtons(Qt::RightButton);
    setZ(folderView->z()+1);
    const auto resize=[this,folderView] {setPosition(folderView->position());setSize(folderView->size());};
    connect(folderView,&QQuickItem::xChanged,this,resize);
    connect(folderView,&QQuickItem::yChanged,this,resize);
    connect(folderView,&QQuickItem::widthChanged,this,resize);
    connect(folderView,&QQuickItem::heightChanged,this,resize);
    resize();
}
void DesktopInputItem::mousePressEvent(QMouseEvent *event) {
    event->accept();
}
void DesktopInputItem::mouseReleaseEvent(QMouseEvent *event) {
    if(event->button()==Qt::RightButton && m_containmentItem
        && QMetaObject::invokeMethod(m_containmentItem,"openContextMenu",Qt::DirectConnection,Q_ARG(QPointF,event->globalPosition())))
        event->accept();
    else event->ignore();
}
}
