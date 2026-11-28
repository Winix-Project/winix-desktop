// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QString>
#include <QPointF>
class QObject;
class QAction;
class QQuickItem;
class QQmlContext;
namespace Plasma { class Containment; }
namespace WinixDesktop::FolderViewBridge {
QQuickItem *view(Plasma::Containment *containment);
QAction *action(QObject *model, const QString &name);
QString displayName(QQuickItem *view, QQuickItem *item);
QQuickItem *delegateImplementation(QQuickItem *item);
QQuickItem *delegateFrame(QQuickItem *item);
bool setNamingEditor(QQuickItem *view, QQuickItem *editor);
QQuickItem *createNativeEditor(QQuickItem *view, QQmlContext *context);
bool namingTargetReady(QQuickItem *view, int modelRow);
bool clearNamingTarget(QObject *editor);
// Resolve private naming hooks before changing any native editor or callback.
bool namingHooks(QQuickItem *view, QQmlContext **context, QQuickItem **listener);
bool refreshContextTarget(QQuickItem *view, const QPointF &scenePosition, QQuickItem **target);
bool openBackgroundMenu(Plasma::Containment *containment, const QPointF &globalPosition);
}
