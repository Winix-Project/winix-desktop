// SPDX-License-Identifier: GPL-2.0-or-later
// Nonvisual adapter for the native Plasma 6.3 Folder View. All bindings restore
// the prior native values when the owning containment-action plugin is removed.
import QtQuick
import QtQuick.Window
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Item {
    id: experience
    required property var folderView
    required property var controller
    required property bool dark
    required property bool fullSelection
    required property bool nativeNaming
    parent: folderView
    property var grid: folderView.view
    property var content: grid ? grid.contentItem : null
    property var textEditor: null
    property var bridges: []
    property var rubberOverlay: null
    property var scrollBridges: []

    function findEditor(item) {
        if (!item) return null;
        if (item.selectionColor !== undefined && item.selectedText !== undefined) return item;
        for (let child of item.children || []) {
            let found = findEditor(child);
            if (found) return found;
        }
        return null;
    }
    function updateEditor() { textEditor = findEditor(folderView.editor); attachScrollbars(folderView); Qt.callLater(updateNativeNaming); }
    function updateNativeNaming() {
        let editor = folderView.editor;
        let item = editor ? editor.targetItem : null;
        let label = item ? item.labelArea : null;
        if (!nativeNaming || !dark || !textEditor || !label || !editor.parent) return;
        textEditor.topPadding = 1; textEditor.bottomPadding = 1;
        textEditor.leftPadding = 1; textEditor.rightPadding = 1;
        textEditor.font = label.font;
        textEditor.renderType = TextEdit.NativeRendering;
        let scale = Screen.devicePixelRatio;
        let origin = editor.parent.mapFromItem(label, -1, -1);
        editor.width = Math.round((label.width + 2) * scale) / scale;
        editor.height = Math.min(Math.ceil(textEditor.contentHeight) + 2, Math.max(3, editor.parent.height - origin.y));
        editor.x = Math.round(origin.x * scale) / scale;
        editor.y = Math.round(origin.y * scale) / scale;
        if (editor.QQC2.ScrollBar.horizontal) editor.QQC2.ScrollBar.horizontal.policy = QQC2.ScrollBar.AlwaysOff;
        if (editor.QQC2.ScrollBar.vertical) editor.QQC2.ScrollBar.vertical.policy = QQC2.ScrollBar.AlwaysOff;
        editor.contentItem.contentX = 0; editor.contentItem.contentY = 0;
    }
    function attachScrollbars(item) {
        if (!item) return;
        if (item.orientation !== undefined && item.position !== undefined && item.size !== undefined && item.contentItem !== undefined
            && !scrollBridges.some(bridge => bridge && bridge.bar === item))
            scrollBridges.push(scrollAdapter.createObject(experience, {bar: item}));
        for (let child of item.children || [])
            if (child !== experience && child.objectName !== "winixdesktop-scrollbar") attachScrollbars(child);
    }
    function attachItems() {
        if (!content) return;
        bridges = bridges.filter(bridge => bridge && typeof bridge.destroy === "function");
        for (let item of content.children) {
            if (item.index === undefined) continue;
            if (bridges.some(bridge => bridge.delegate === item)) continue;
            bridges.push(highlight.createObject(experience, {delegate: item, itemModel: controller.delegateModel(item)}));
        }
    }
    function updateRubberBand() {
        if (folderView.rubberBand && dark)
            rubberOverlay = rubber.createObject(folderView.rubberBand.parent, {band: folderView.rubberBand});
    }
    Component.onCompleted: { Qt.callLater(attachItems); Qt.callLater(updateEditor); }
    Component.onDestruction: {
        for (let bridge of bridges) if (bridge && typeof bridge.destroy === "function") bridge.destroy();
        if (rubberOverlay && typeof rubberOverlay.destroy === "function") rubberOverlay.destroy();
        for (let bridge of scrollBridges) if (bridge && typeof bridge.destroy === "function") bridge.destroy();
    }
    Connections {
        target: experience.content
        function onChildrenChanged() { Qt.callLater(experience.attachItems); }
    }
    Connections {
        target: experience.folderView
        function onEditorChanged() { Qt.callLater(experience.updateEditor); }
        function onRubberBandChanged() { experience.updateRubberBand(); }
    }
    Connections {
        target: experience.nativeNaming ? experience.folderView.editor : null
        function onTargetItemChanged() { Qt.callLater(experience.updateNativeNaming); }
        function onTextChanged() { Qt.callLater(experience.updateNativeNaming); }
        function onWidthChanged() { Qt.callLater(experience.updateNativeNaming); }
        function onHeightChanged() { Qt.callLater(experience.updateNativeNaming); }
    }
    Connections {
        target: experience.nativeNaming ? experience.textEditor : null
        function onContentHeightChanged() { Qt.callLater(experience.updateNativeNaming); }
    }
    Connections {
        target: experience.folderView.Window.window
        function onActiveChanged() {
            if (experience.folderView.Window.active && experience.textEditor && experience.folderView.editor.visible)
                experience.textEditor.forceActiveFocus();
        }
    }
    Component {
        id: scrollAdapter
        Item {
            id: scrollItem
            objectName: "winixdesktop-scrollbar"
            required property var bar
            property var handle: bar ? bar.contentItem : null
            parent: bar
            x: handle ? handle.x : 0; y: handle ? handle.y : 0
            width: handle ? handle.width : 0; height: handle ? handle.height : 0
            z: 1
            visible: experience.dark && !!bar
            Component.onCompleted: experience.controller.track(bar,scrollItem)
            Binding { target: scrollItem.handle; property: "opacity"; value: 0; when: experience.dark && !!scrollItem.handle; restoreMode: Binding.RestoreBindingOrValue }
            Rectangle {
                anchors.centerIn: parent
                property real thickness: scrollItem.bar && (scrollItem.bar.pressed || scrollItem.bar.hovered) ? 7.6 : 5.6
                width: scrollItem.bar && scrollItem.bar.orientation === Qt.Vertical ? thickness : parent.width
                height: scrollItem.bar && scrollItem.bar.orientation === Qt.Horizontal ? thickness : parent.height
                radius: thickness / 2
                color: !scrollItem.bar || !scrollItem.bar.enabled ? "#282828" : (scrollItem.bar.pressed || scrollItem.bar.hovered) ? "#4a4a4a" : "#303030"
            }
        }
    }
    Component {
        id: highlight
        Rectangle {
            id: highlightRect
            objectName: "winixdesktop-item-highlight"
            required property var delegate
            required property var itemModel
            property var nativeImplementation: delegate && delegate.actionsOverlay ? experience.controller.delegateImplementation(delegate) : null
            property var popupButton: nativeImplementation ? nativeImplementation.popupButton || null : null
            property var toolTip: delegate ? delegate.toolTip || (nativeImplementation ? nativeImplementation.toolTip || null : null) : null
            parent: delegate && delegate.actionsOverlay ? experience.controller.delegateFrame(delegate) : null
            anchors.fill: parent
            z: -1
            radius: 0
            visible: !!delegate && !delegate.blank && experience.fullSelection && (delegate.selected || experience.grid.hoveredItem === delegate)
            // Composite neutral white over the real wallpaper. Selection stays
            // stronger than hover, including while another window owns focus.
            color: experience.dark ? Qt.rgba(1, 1, 1, delegate && delegate.selected ? 0.30 : 0.15)
                                   : delegate && delegate.selected ? Kirigami.Theme.highlightColor
                                       : Qt.rgba(Kirigami.Theme.highlightColor.r,Kirigami.Theme.highlightColor.g,Kirigami.Theme.highlightColor.b,0.25)
            Binding {
                target: highlightRect.parent ? highlightRect.parent.item : null
                property: "visible"
                value: false
                when: experience.fullSelection
                restoreMode: Binding.RestoreBindingOrValue
            }
            function dismissFolderPreview() {
                if (delegate && delegate.popupDialog) delegate.closePopup();
            }
            Component.onCompleted: {
                experience.controller.track(delegate,highlightRect);
                Qt.callLater(dismissFolderPreview);
            }
            // Plasma creates this arrow lazily on hover. Suppress its rendering
            // and hit target, preserving normal icon selection/activation.
            Binding { target: highlightRect.popupButton; property: "visible"; value: false; when: !!highlightRect.popupButton; restoreMode: Binding.RestoreBindingOrValue }
            Binding { target: highlightRect.popupButton; property: "enabled"; value: false; when: !!highlightRect.popupButton; restoreMode: Binding.RestoreBindingOrValue }
            // ToolTipArea also supplies native hover tracking. Keep that input
            // enabled while suppressing tooltips, even for truncated labels.
            Binding { target: highlightRect.toolTip; property: "active"; value: false; when: !!highlightRect.toolTip; restoreMode: Binding.RestoreBindingOrValue }
            Connections {
                target: highlightRect.delegate
                function onPopupDialogChanged() { Qt.callLater(highlightRect.dismissFolderPreview); }
            }
            Binding {
                target: delegate ? delegate.iconArea : null
                property: "source"
                when: !!itemModel && !!itemModel.isDir
                value: itemModel && experience.controller.plainFolderIcon(itemModel.decoration) ? experience.controller.folderIcon() : (itemModel ? itemModel.decoration : "")
                restoreMode: Binding.RestoreBindingOrValue
            }
        }
    }
    Component {
        id: rubber
        Rectangle {
            id: bandRect
            required property var band
            x: band ? band.x : 0; y: band ? band.y : 0
            width: band ? band.width : 0; height: band ? band.height : 0
            z: 99999
            color: "#400078d7"
            border.color: "#0078d7"
            border.width: 1
            opacity: band ? band.opacity : 0
            Binding { target: band; property: "visible"; value: false; restoreMode: Binding.RestoreBindingOrValue }
            Component.onCompleted: experience.controller.track(band,bandRect)
        }
    }
    Binding { target: experience.textEditor; property: "color"; value: "white"; when: experience.dark && !!experience.textEditor; restoreMode: Binding.RestoreBindingOrValue }
    Binding { target: experience.textEditor; property: "selectionColor"; value: "#0078d7"; when: experience.dark && !!experience.textEditor; restoreMode: Binding.RestoreBindingOrValue }
    Binding { target: experience.textEditor; property: "selectedTextColor"; value: "white"; when: experience.dark && !!experience.textEditor; restoreMode: Binding.RestoreBindingOrValue }
    Binding { target: experience.textEditor ? experience.textEditor.background : null; property: "color"; value: "#141414"; when: experience.dark && !!experience.textEditor; restoreMode: Binding.RestoreBindingOrValue }
    Binding { target: experience.textEditor ? experience.textEditor.background : null; property: "radius"; value: 0; when: experience.dark && !!experience.textEditor; restoreMode: Binding.RestoreBindingOrValue }
    Binding { target: experience.textEditor ? experience.textEditor.background : null; property: "border.color"; value: "white"; when: experience.dark && !!experience.textEditor; restoreMode: Binding.RestoreBindingOrValue }
    MouseArea {
        parent: experience.textEditor
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        onClicked: mouse => { let point = mapToGlobal(mouse.x,mouse.y); experience.controller.showEditorMenu(point.x,point.y); }
    }
}
