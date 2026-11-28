// SPDX-License-Identifier: GPL-2.0-or-later
#include "folderviewbridge.h"
#include <QAction>
#include <QAbstractItemModel>
#include <QQuickItem>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQmlComponent>
#include <QQmlProperty>
#include <Plasma/Containment>
#include <PlasmaQuick/AppletQuickItem>

namespace WinixDesktop::FolderViewBridge {
QQuickItem *view(Plasma::Containment *containment)
{
    if (!containment || !containment->isUiReady()) return nullptr;
    auto *root = PlasmaQuick::AppletQuickItem::itemForApplet(containment);
    if (!root) return nullptr;
    // A missing private property leaves the native desktop untouched.
    return qobject_cast<QQuickItem *>(QQmlProperty::read(root, QStringLiteral("folderViewLayer.view")).value<QObject *>());
}

QAction *action(QObject *model, const QString &name)
{
    if (!model || model->metaObject()->indexOfMethod("action(QString)") < 0) return nullptr;
    QAction *result = nullptr;
    if (!QMetaObject::invokeMethod(model, "action", Qt::DirectConnection,
                                  Q_RETURN_ARG(QAction *, result), Q_ARG(QString, name))) return nullptr;
    return result;
}

QString displayName(QQuickItem *view, QQuickItem *item)
{
    if (!item) return {};
    auto *grid = view ? view->property("view").value<QObject *>() : nullptr;
    auto *model = grid ? qobject_cast<QAbstractItemModel *>(grid->property("model").value<QObject *>()) : nullptr;
    if (model && item->property("index").isValid()) {
        const auto index = model->index(item->property("index").toInt(), 0);
        const auto value = model->data(index, Qt::DisplayRole);
        if (index.isValid() && value.isValid()) return value.toString();
    }
    // Plasma 6.7 exposes required model roles directly; older delegates used
    // a 'name' alias. The public model role above remains the preferred source.
    for (const auto *name : {"display", "name"}) {
        const auto value = item->property(name);
        if (value.isValid()) return value.toString();
    }
    return {};
}

QQuickItem *delegateImplementation(QQuickItem *item)
{
    auto *actions = item ? qobject_cast<QQuickItem *>(item->property("actionsOverlay").value<QObject *>()) : nullptr;
    for (auto *parent = actions ? actions->parentItem() : nullptr; parent && parent != item; parent = parent->parentItem())
        if (parent->property("popupButton").isValid() && parent->property("toolTip").isValid()) return parent;
    return actions ? actions->parentItem() : nullptr;
}

QQuickItem *delegateFrame(QQuickItem *item)
{
    if (!item) return nullptr;
    if (auto *frame = qobject_cast<QQuickItem *>(item->property("frame").value<QObject *>())) return frame;
    if (auto *implementation = delegateImplementation(item))
        for (auto *child : implementation->childItems())
            if (child->property("sourceComponent").isValid() && child->property("iconShadow").isValid()) return child;
    return nullptr;
}

bool setNamingEditor(QQuickItem *view, QQuickItem *editor)
{
    if (!view) return false;
    const QQmlProperty property(view, QStringLiteral("editor"));
    const auto *type = property.propertyMetaType().metaObject();
    if (!property.isWritable() || (editor && type && !editor->metaObject()->inherits(type))) return false;
    return property.write(QVariant::fromValue(editor));
}

QQuickItem *createNativeEditor(QQuickItem *view, QQmlContext *context)
{
    auto *grid = view ? view->property("view").value<QObject *>() : nullptr;
    if (!grid || !context) return nullptr;
    QQmlExpression expression(context, grid, QStringLiteral("editorComponent"));
    auto *factory = qobject_cast<QQmlComponent *>(expression.evaluate().value<QObject *>());
    if (expression.hasError() || !factory || !factory->isReady()) return nullptr;
    return qobject_cast<QQuickItem *>(factory->create(factory->creationContext()));
}

bool namingTargetReady(QQuickItem *view, int modelRow)
{
    auto *grid = view ? view->property("view").value<QObject *>() : nullptr;
    auto *positioner = grid ? qobject_cast<QAbstractItemModel *>(grid->property("model").value<QObject *>()) : nullptr;
    if (!positioner || modelRow < 0) return false;
    for (int slot = 0; slot < positioner->rowCount(); ++slot) {
        int mapped = -1;
        if (!QMetaObject::invokeMethod(positioner, "map", Q_RETURN_ARG(int, mapped), Q_ARG(int, slot))) return false;
        if (mapped != modelRow) continue;
        if (!QQmlProperty::write(grid, QStringLiteral("currentIndex"), slot)) return false;
        // Selection and currentIndex are separate on newer Folder View. Wait
        // for its asynchronous delegate rather than opening an empty editor.
        auto *item = grid->property("currentItem").value<QObject *>();
        return item && item->property("index").toInt() == slot;
    }
    return false;
}

bool clearNamingTarget(QObject *editor)
{
    // A QQuickItem* null cannot be converted to every generated QML delegate
    // type through QObject::setProperty. QML's untyped null works for both.
    return editor && QQmlProperty::write(editor, QStringLiteral("targetItem"), QVariant::fromValue(nullptr));
}

bool namingHooks(QQuickItem *view, QQmlContext **context, QQuickItem **listener)
{
    *context = nullptr;
    *listener = nullptr;
    if (!view || !qmlEngine(view)) return false;
    auto *model = view->property("model").value<QObject *>();
    if (!model || model->metaObject()->indexOfMethod("action(QString)") < 0
        || !QQmlProperty(view, QStringLiteral("editor")).isWritable()) return false;
    auto *grid = view->property("view").value<QObject *>();
    *context = grid ? qmlContext(grid) : nullptr;
    if (!*context) return false;
    QQmlExpression expression(*context, grid, QStringLiteral("listener"));
    *listener = qobject_cast<QQuickItem *>(expression.evaluate().value<QObject *>());
    return !expression.hasError() && *listener;
}

bool refreshContextTarget(QQuickItem *view, const QPointF &scenePosition, QQuickItem **target)
{
    *target = nullptr;
    if (!view || !view->isVisible() || !view->contains(view->mapFromScene(scenePosition))) return false;
    auto *editor = view->property("editor").value<QObject *>();
    if (editor && editor->property("visible").toBool()) return false;
    auto *grid = qobject_cast<QQuickItem *>(view->property("view").value<QObject *>());
    auto *content = grid ? qobject_cast<QQuickItem *>(grid->property("contentItem").value<QObject *>()) : nullptr;
    if (!content || !QQmlProperty(grid, QStringLiteral("hoveredItem")).isWritable()
        || !QQmlProperty(grid, QStringLiteral("currentIndex")).isWritable()) return false;
    // Like newer native Folder View, hit-test the click rather than reusing hover
    // from a closed popup. Only private properties checked above are written.
    for (auto *item : content->childItems()) {
        if (item->isVisible() && item->property("index").isValid() && !item->property("blank").toBool()
            && item->property("iconArea").value<QObject *>()
            && item->contains(item->mapFromScene(scenePosition))) {
            *target = item;
            break;
        }
    }
    grid->setProperty("currentIndex", *target ? (*target)->property("index").toInt() : -1);
    return QQmlProperty::write(grid, QStringLiteral("hoveredItem"), QVariant::fromValue(*target));
}

bool openBackgroundMenu(Plasma::Containment *containment, const QPointF &globalPosition)
{
    auto *root = containment ? PlasmaQuick::AppletQuickItem::itemForApplet(containment) : nullptr;
    return root && QMetaObject::invokeMethod(root, "openContextMenu", Qt::DirectConnection,
                                            Q_ARG(QPointF, globalPosition));
}
}
