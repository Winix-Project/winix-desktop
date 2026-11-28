// SPDX-License-Identifier: GPL-2.0-or-later
#include "folderviewbridge.h"
#include <QQuickItem>
#include <QTest>
#include <QAbstractListModel>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQmlProperty>

class Names : public QAbstractListModel {
public:
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : 1; }
    QVariant data(const QModelIndex &index, int role) const override {
        return index.isValid() && role == Qt::DisplayRole ? QVariant(QStringLiteral("from native model")) : QVariant{};
    }
};

class Grid : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(QQuickItem *contentItem MEMBER content)
    Q_PROPERTY(QQuickItem *hoveredItem MEMBER hovered)
    Q_PROPERTY(int currentIndex MEMBER current)
    Q_PROPERTY(QQuickItem *currentItem MEMBER currentItem)
public:
    QQuickItem *content=nullptr, *hovered=nullptr;
    QQuickItem *currentItem=nullptr;
    int current=9;
};
class View : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(QQuickItem *view MEMBER grid)
    Q_PROPERTY(QObject *editor MEMBER editor)
public:
    QQuickItem *grid=nullptr;
    QObject *editor=nullptr;
};
class Delegate : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(int index MEMBER row)
    Q_PROPERTY(bool blank MEMBER blank)
    Q_PROPERTY(QObject *iconArea MEMBER icon)
public:
    int row=0;
    bool blank=false;
    QObject *icon=nullptr;
};
class NativeEditor : public QQuickItem {
    Q_OBJECT
public:
    using QQuickItem::QQuickItem;
};
class MappedNames : public Names {
    Q_OBJECT
public:
    int rowCount(const QModelIndex &parent = {}) const override {return parent.isValid()?0:3;}
    Q_INVOKABLE int map(int slot) const {return slot==2?0:-1;}
};
class BridgeTest : public QObject {
    Q_OBJECT
private Q_SLOTS:
    void namingSelectsTheMappedSlotAndWaitsForItsDelegate() {
        View view;Grid grid;view.grid=&grid;MappedNames positioner;
        grid.setProperty("model",QVariant::fromValue<QObject *>(&positioner));
        QVERIFY(!WinixDesktop::FolderViewBridge::namingTargetReady(&view,0));
        QCOMPARE(grid.current,2);
        Delegate stale;stale.row=1;grid.currentItem=&stale;
        QVERIFY(!WinixDesktop::FolderViewBridge::namingTargetReady(&view,0));
        Delegate ready;ready.row=2;grid.currentItem=&ready;
        QVERIFY(WinixDesktop::FolderViewBridge::namingTargetReady(&view,0));
        QVERIFY(!WinixDesktop::FolderViewBridge::namingTargetReady(&view,8));
        QCOMPARE(grid.current,2);
    }
    void boundTypedEditorUsesItsNativeFactory() {
        qmlRegisterType<NativeEditor>("WinixBridgeQa",1,0,"NativeEditor");
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            pragma ComponentBehavior: Bound
            import QtQuick
            import WinixBridgeQa 1.0
            Item {
                id: nativeView
                property string marker: "native creation context"
                property NativeEditor editor: null
                property Item view: Item {}
                Component { id: editorComponent; NativeEditor { objectName: nativeView.marker; property NativeEditor targetItem: null } }
            }
        )",QUrl("qrc:/qa/typed-native-view.qml"));
        QScopedPointer<QObject> object(component.create());
        QVERIFY2(object,qPrintable(component.errorString()));
        auto *view=qobject_cast<QQuickItem *>(object.data());
        QQuickItem incompatible;
        QVERIFY(!WinixDesktop::FolderViewBridge::setNamingEditor(view,&incompatible));
        QVERIFY(!view->property("editor").value<QObject *>());
        auto *grid=view->property("view").value<QObject *>();
        QScopedPointer<QQuickItem> editor(WinixDesktop::FolderViewBridge::createNativeEditor(view,qmlContext(grid)));
        QVERIFY(editor);QCOMPARE(editor->objectName(),QStringLiteral("native creation context"));
        QVERIFY(WinixDesktop::FolderViewBridge::setNamingEditor(view,editor.data()));
        QCOMPARE(view->property("editor").value<QObject *>(),editor.data());
        QVERIFY(QQmlProperty::write(editor.data(),QStringLiteral("targetItem"),QVariant::fromValue(editor.data())));
        QCOMPARE(editor->property("targetItem").value<QObject *>(),editor.data());
        QVERIFY(WinixDesktop::FolderViewBridge::clearNamingTarget(editor.data()));
        QVERIFY(!editor->property("targetItem").value<QObject *>());
        NativeEditor original;
        QVERIFY(WinixDesktop::FolderViewBridge::setNamingEditor(view,&original));
        QCOMPARE(view->property("editor").value<QObject *>(),&original);
        QVERIFY(WinixDesktop::FolderViewBridge::setNamingEditor(view,nullptr));
    }
    void delegateFrameUsesNativeCapabilitiesAcrossLayouts() {
        QQuickItem delegate,implementation,frame,actions,tip;
        implementation.setParentItem(&delegate);frame.setParentItem(&implementation);actions.setParentItem(&frame);
        implementation.setProperty("popupButton",QVariant::fromValue<QObject *>(nullptr));
        implementation.setProperty("toolTip",QVariant::fromValue<QObject *>(&tip));
        frame.setProperty("sourceComponent",QVariant::fromValue<QObject *>(nullptr));
        frame.setProperty("iconShadow",QVariant::fromValue<QObject *>(nullptr));
        delegate.setProperty("actionsOverlay",QVariant::fromValue<QObject *>(&actions));
        QCOMPARE(WinixDesktop::FolderViewBridge::delegateImplementation(&delegate),&implementation);
        QCOMPARE(WinixDesktop::FolderViewBridge::delegateFrame(&delegate),&frame);
        QQuickItem oldFrame;delegate.setProperty("frame",QVariant::fromValue<QObject *>(&oldFrame));
        QCOMPARE(WinixDesktop::FolderViewBridge::delegateFrame(&delegate),&oldFrame);
    }
    void namesUseThePublicModelRoleAcrossDelegateLayouts() {
        View view;Grid grid;view.grid=&grid;Delegate item;
        Names names;grid.setProperty("model",QVariant::fromValue<QObject *>(&names));
        item.setProperty("name","old alias");item.setProperty("display","new role");
        QCOMPARE(WinixDesktop::FolderViewBridge::displayName(&view,&item),QStringLiteral("from native model"));
        QCOMPARE(WinixDesktop::FolderViewBridge::displayName(nullptr,&item),QStringLiteral("new role"));
        QQuickItem old;old.setProperty("name","legacy name");
        QCOMPARE(WinixDesktop::FolderViewBridge::displayName(nullptr,&old),QStringLiteral("legacy name"));
    }
    void contextTargetUsesTheClickRatherThanStaleHover() {
        View view; view.setSize({400,300});
        Grid grid; grid.setParentItem(&view); grid.setSize(view.size()); view.grid=&grid;
        QQuickItem content; content.setParentItem(&grid); content.setSize(grid.size()); grid.content=&content;
        Delegate first, second;
        first.setParentItem(&content);first.setPosition({10,10});first.setSize({80,80});first.row=3;first.icon=&first;
        second.setParentItem(&content);second.setPosition({110,10});second.setSize({80,80});second.row=7;second.icon=&second;
        grid.hovered=&first;grid.current=3;
        QQuickItem *target=nullptr;
        QVERIFY(WinixDesktop::FolderViewBridge::refreshContextTarget(&view,{140,40},&target));
        QCOMPARE(target,&second);QCOMPARE(grid.hovered,&second);QCOMPARE(grid.current,7);
        QVERIFY(WinixDesktop::FolderViewBridge::refreshContextTarget(&view,{300,200},&target));
        QVERIFY(!target);QVERIFY(!grid.hovered);QCOMPARE(grid.current,-1);
        grid.hovered=&first;grid.current=3;
        QVERIFY(!WinixDesktop::FolderViewBridge::refreshContextTarget(&view,{500,400},&target));
        QCOMPARE(grid.hovered,&first);QCOMPARE(grid.current,3);
        QQuickItem editor;view.editor=&editor;
        QVERIFY(!WinixDesktop::FolderViewBridge::refreshContextTarget(&view,{140,40},&target));
        QCOMPARE(grid.hovered,&first);QCOMPARE(grid.current,3);
    }
    void unsupportedNativeViewIsNotModified() {
        View view;view.setSize({400,300});
        QQuickItem grid;grid.setParentItem(&view);view.grid=&grid;
        QQuickItem *target=nullptr;
        const auto properties=grid.dynamicPropertyNames();
        QVERIFY(!WinixDesktop::FolderViewBridge::refreshContextTarget(&view,{20,20},&target));
        QCOMPARE(grid.dynamicPropertyNames(),properties);
    }
};
QTEST_MAIN(BridgeTest)
#include "folderviewbridge-test.moc"
