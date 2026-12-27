pragma ComponentBehavior: Bound
import QtQuick

// A menu: .menu of design/orla-kit.css. Each item is { label, symbol, keys, checked, danger, disabled, run }, or
// { separator: true }. One with "items" has a menu of its own, which whoever shows this one opens beside its line.
FocusScope {
    id: root

    required property var items
    // Inside of a window, where nothing blurs what is behind: as opaque as that sheet, with the color that the glass has.
    property bool overSheet: false
    // A pointer that was already where the menu opens does not take the mark from the keyboard. One that moves does.
    property bool followsPointer: true
    // With more than fits in it, the menu scrolls.
    property real maximumHeight: Infinity
    // The line whose own menu is open, or -1.
    property int openBranch: -1

    signal chosen(item: var)
    signal marked(index: int, byKeyboard: bool)
    signal branchRequested(index: int, byKeyboard: bool)

    function move(step) {
        const count = buttons.count
        let index = -1
        for (let i = 0; i < count; ++i) {
            if (buttons.itemAt(i)?.activeFocus) {
                index = i
            }
        }
        for (let tried = 0; tried < count; ++tried) {
            index = index < 0 ? (step > 0 ? 0 : count - 1) : (index + step + count) % count
            const next = buttons.itemAt(index) as Line
            if (next?.enabled && next.isButton) {
                mark(next)
                return
            }
        }
    }
    function mark(line) {
        line.forceActiveFocus(Qt.TabFocusReason)
        view.contentY = Math.max(line.y + line.height - view.height, Math.min(line.y, view.contentY))
    }
    function markAt(index) {
        ignorePointer()
        mark(buttons.itemAt(index) as Line)
    }
    // Where a line is in this menu.
    function placeOf(index) {
        const line = buttons.itemAt(index)
        return line.mapToItem(root, Qt.rect(0, 0, line.width, line.height))
    }
    function ignorePointer() {
        followsPointer = false
        pointer.rests = false
        arrival.restart()
    }
    function moveTo(last) {
        ignorePointer()
        forceActiveFocus()
        panel.forceActiveFocus()
        move(last ? -1 : 1)
    }
    // The option in use, in a list of them.
    function moveToChecked() {
        ignorePointer()
        for (let i = 0; i < buttons.count; ++i) {
            const line = buttons.itemAt(i) as Line
            if (line?.enabled && line.modelData.checked) {
                mark(line)
                return
            }
        }
        moveTo(false)
    }
    // The size is needed before the menu is shown, and columns only place their items later.
    function layOut() {
        column.forceLayout()
        column.measure()
        view.contentY = 0
    }
    // Without an item marked, as when the menu was opened with the pointer.
    function clearMark() {
        followsPointer = true
        panel.forceActiveFocus()
    }

    component Line: FocusScope {
        id: line

        required property var modelData
        required property int index
        readonly property bool isButton: !modelData.separator
        readonly property bool branches: modelData.items !== undefined
        readonly property real wanted: button.implicitWidth

        enabled: isButton && !modelData.disabled
        width: column.width
        height: isButton ? Theme.menuItemHeight : 1 + 2 * Theme.menuLineMargin

        MenuItemButton {
            id: button

            anchors.fill: parent
            visible: line.isButton
            focus: true
            text: line.modelData.label ?? ""
            keys: line.modelData.keys ?? ""
            symbol: line.modelData.checked ? "check" : line.modelData.symbol ?? ""
            checkable: line.modelData.checked !== undefined
            checked: line.modelData.checked ?? false
            danger: line.modelData.danger ?? false
            followsPointer: root.followsPointer
            branches: line.branches
            opened: root.openBranch === line.index
            onActiveFocusChanged: {
                if (activeFocus) {
                    root.marked(line.index, visualFocus)
                }
            }
            onClicked: {
                if (line.branches) {
                    root.branchRequested(line.index, visualFocus)
                } else {
                    root.chosen(line.modelData)
                }
            }
            Keys.onRightPressed: event => {
                event.accepted = line.branches
                if (line.branches) {
                    root.branchRequested(line.index, true)
                }
            }
        }
        Rectangle {
            visible: !line.isButton
            x: Theme.menuLineInset
            y: Theme.menuLineMargin
            width: parent.width - 2 * x
            height: 1
            color: Theme.controlLine
        }
    }

    implicitWidth: Math.max(Theme.menuMinimumWidth, Math.min(Theme.menuMaximumWidth, column.widest + 2 * Theme.menuPadding))
    implicitHeight: Math.min(maximumHeight, column.implicitHeight + 2 * Theme.menuPadding)
    Accessible.role: Accessible.PopupMenu
    Accessible.name: qsTr("Menu")
    Keys.onUpPressed: move(-1)
    Keys.onDownPressed: move(1)
    Keys.onTabPressed: move(1)
    Keys.onBacktabPressed: move(-1)
    Keys.onPressed: event => {
        if (event.key === Qt.Key_Home || event.key === Qt.Key_End) {
            moveTo(event.key === Qt.Key_End)
            event.accepted = true
        }
    }

    HoverHandler {
        id: pointer

        property bool rests: false
        property point place

        onPointChanged: {
            if (root.followsPointer || !hovered) {
                return
            }
            if (!rests && arrival.running) {
                rests = true
                place = point.scenePosition
            } else if (!rests || point.scenePosition !== place) {
                root.followsPointer = true
            }
        }
    }
    // After this, one that comes was somewhere else before.
    Timer { id: arrival; interval: 250 }
    // A click between two items does not close the menu.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
    }
    Glass {
        id: panel

        anchors.fill: parent
        focus: true
        radius: Theme.menuRadius
        density: Theme.menuDensity
        color: root.overSheet ? Qt.tint(Theme.sheet, Theme.denserFrame(density)) : Theme.denserFrame(density)
    }
    Flickable {
        id: view

        readonly property bool isShort: contentHeight > height

        x: Theme.menuPadding
        y: Theme.menuPadding
        width: root.width - 2 * Theme.menuPadding
        height: root.height - 2 * Theme.menuPadding
        contentWidth: width
        contentHeight: column.implicitHeight
        interactive: isShort
        clip: isShort
        boundsBehavior: Flickable.StopAtBounds
        // The wheel and fingers move it, and the button of the mouse is for the lines.
        acceptedButtons: Qt.NoButton

        Column {
            id: column

            property real widest: 0

            function measure() {
                let most = 0
                for (let i = 0; i < buttons.count; ++i) {
                    most = Math.max(most, (buttons.itemAt(i) as Line)?.wanted ?? 0)
                }
                widest = most
            }

            width: view.width

            Repeater {
                id: buttons

                model: root.items

                Line {}
            }
        }
    }
    ScrollBar {
        x: root.width - width
        y: view.y
        height: view.height
        orientation: Qt.Vertical
        size: view.visibleArea.heightRatio
        position: view.visibleArea.yPosition
        // Without it, nobody would know that there is more.
        near: true
        onPositionChanged: {
            if (pressed) {
                view.contentY = position * view.contentHeight
            }
        }
    }
}
