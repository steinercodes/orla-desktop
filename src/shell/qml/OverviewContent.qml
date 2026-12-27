pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Shell

// What the shell draws of the overview on one monitor, over the windows that the compositor makes smaller: .ovs, .ov and
// the tools of design/Main.dc.html. Not the wallpaper behind it.
FocusScope {
    id: root

    required property var windows
    required property int windowCount
    required property var desktops
    // OverviewScreen.
    required property rect room
    required property size miniature
    required property int windowsTop
    required property OverviewDrag drag
    required property string output
    // Of this monitor among all of them.
    property point origin: Qt.point(0, 0)
    // The compositor can arrange windows.
    property bool arranges: true
    // The desktop whose name is being written.
    property string edited: ""
    property var wallpaperOf: desktop => "orla"

    // For the glass.
    readonly property list<rect> areas: [Qt.rect(tools.x, tools.y, tools.width, tools.height),
        ...(ghost.visible ? [Qt.rect(ghost.x, ghost.y, ghost.width, ghost.height)] : [])]
    readonly property string desktopUnderPointer: drag.active ? desktopAt(Qt.point(drag.point.x - origin.x, drag.point.y - origin.y)) : ""

    signal closed()
    signal windowChosen(window: string)
    signal windowClosed(window: string)
    signal windowMenuRequested(window: string, point: point)
    signal windowDragged(window: string, middle: point)
    // To a desktop, to "new" or, when it is empty, back to its place.
    signal windowDropped(window: string, desktop: string)
    signal desktopChosen(desktop: string)
    signal desktopAdded()
    signal desktopRemoved(desktop: string)
    signal desktopRenamed(desktop: string, name: string)
    signal desktopMenuRequested(desktop: desktopCell, point: point)
    signal arranged(kind: string)
    signal allClosed()

    // With the keyboard on the window that was in use.
    function reset(active) {
        focusLost = null
        acceptName()
        strip.contentX = 0
        const cell = items(cells).find(one => one.entry.id === active) ?? cells.itemAt(0)
        const button = cell?.button ?? currentPlace()
        button.forceActiveFocus(Qt.OtherFocusReason)
    }
    // Where the keyboard is when there is no window.
    function currentPlace() {
        return items(places).find(place => place.entry.current)?.button ?? add
    }
    // As in the prototype, a name that is being written is good when the person goes elsewhere.
    function acceptName() {
        items(places).find(place => place.edited)?.button.forceActiveFocus(Qt.OtherFocusReason)
    }

    // What was there goes away with the keyboard: the one that takes its place gets it.
    property var focusLost: null

    function leave(repeater, index, button) {
        // Also while the window itself is without the keyboard, as for a moment after a shortcut: it gets it back.
        if (button.focus) {
            // The window remembers whether that came from the keyboard: see FocusKeeper.
            const reason = !Window.active ? Qt.ActiveWindowFocusReason : button.visualFocus ? Qt.TabFocusReason : Qt.OtherFocusReason
            focusLost = { repeater: repeater, index: index, reason: reason }
            Qt.callLater(findFocus)
        }
    }
    function findFocus() {
        if (focusLost) {
            const { repeater, index, reason } = focusLost
            const next = repeater.itemAt(Math.min(index, repeater.count - 1))?.button ?? currentPlace()
            focusLost = null
            next.forceActiveFocus(reason)
        }
    }
    function appear() {
        appears.restart()
    }
    function items(repeater) {
        return Array.from({ length: repeater.count }, (_, i) => repeater.itemAt(i)).filter(item => item !== null)
    }
    // The end of a drag, wherever the pointer still goes.
    function drop(desktop) {
        if (drag.active) {
            const window = drag.window.id
            drag.stop()
            windowDropped(window, desktop)
        }
    }
    function desktopAt(point) {
        const inside = item => item.contains(item.mapFromItem(root, point))
        return inside(add) ? "new" : items(places).find(inside)?.entry.id ?? ""
    }

    // Everything with the keyboard, in the rows that a person sees.
    function rows() {
        const all = [...items(places).map(place => place.button), add, ...items(cells).map(cell => cell.button),
            ...buttons.children.filter(button => button instanceof BarButton && button.enabled)]
            .map(item => ({ item: item, at: item.mapToItem(root, item.width / 2, item.height / 2) }))
            .sort((one, other) => one.at.y - other.at.y || one.at.x - other.at.x)
        const rows = []
        for (const one of all) {
            const last = rows[rows.length - 1]
            if (last && Math.abs(last[0].at.y - one.at.y) < 3) {
                last.push(one)
                last.sort((a, b) => a.at.x - b.at.x)
            } else {
                rows.push([one])
            }
        }
        return rows
    }
    function move(across, down) {
        const all = rows()
        const focused = root.Window.activeFocusItem
        const row = all.findIndex(items => items.some(one => one.item === focused))
        if (row < 0) {
            const first = items(cells)[0]?.button ?? currentPlace()
            first.forceActiveFocus(Qt.TabFocusReason)
            return
        }
        const place = all[row].findIndex(one => one.item === focused)
        const from = all[row][place].at
        const next = down === 0 ? all[row][place + across]
            : (all[row + down] ?? []).reduce((best, one) => !best || Math.abs(one.at.x - from.x) < Math.abs(best.at.x - from.x) ? one : best, null)
        // When there is nothing further, at least it is seen where the keyboard is.
        all[row][place].item.focusReason = Qt.TabFocusReason
        next?.item.forceActiveFocus(across > 0 || down > 0 ? Qt.TabFocusReason : Qt.BacktabFocusReason)
    }
    function showInStrip(item) {
        const left = item.mapToItem(line, 0, 0).x
        strip.contentX = Math.max(0, Math.min(strip.contentWidth - strip.width,
            Math.max(left + item.width + Theme.overviewStripSidePadding - strip.width, Math.min(strip.contentX, left - Theme.overviewStripSidePadding))))
    }

    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Overview")
    onDesktopUnderPointerChanged: drag.report(output, desktopUnderPointer)
    Keys.onLeftPressed: move(-1, 0)
    Keys.onRightPressed: move(1, 0)
    Keys.onUpPressed: move(0, -1)
    Keys.onDownPressed: move(0, 1)
    Keys.onEscapePressed: {
        if (drag.active) {
            drop("")
        } else {
            closed()
        }
    }

    // Here and not in each window, because a handler makes its item take all the buttons of the mouse: what is behind
    // would not get them.
    DragHandler {
        id: grab

        property OverviewCell held: null

        target: null
        dragThreshold: held ? Theme.overviewDragThreshold : 32767
        onActiveChanged: {
            if (active) {
                root.drag.start(held.entry)
            } else {
                root.drop(root.drag.target)
            }
        }
        onCentroidChanged: {
            if (!active) {
                const press = centroid.scenePressPosition
                held = root.items(cells).find(cell => cell.contains(cell.mapFromItem(null, press))) ?? null
            } else if (root.drag.active) {
                const at = centroid.scenePosition
                const moved = Qt.point(at.x - centroid.scenePressPosition.x, at.y - centroid.scenePressPosition.y)
                const area = root.drag.window.area
                root.drag.point = Qt.point(root.origin.x + at.x, root.origin.y + at.y)
                root.windowDragged(root.drag.window.id, Qt.point(root.origin.x + area.x + area.width / 2 + moved.x,
                    root.origin.y + area.y + area.height / 2 + moved.y))
            }
        }
    }
    MouseArea {
        anchors.fill: parent
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Close the overview")
        Accessible.onPressAction: root.closed()
        onClicked: root.closed()
    }
    Item {
        id: windowArea

        anchors.fill: parent

        Repeater {
            id: cells

            model: root.windows
            onItemRemoved: (index, item) => root.leave(cells, index, (item as OverviewCell).button)

            OverviewCell {
                id: cell

                dragged: root.drag.active && root.drag.window.id === entry.id
                onChosen: root.windowChosen(entry.id)
                onCloseRequested: root.windowClosed(entry.id)
                onMenuRequested: point => root.windowMenuRequested(entry.id, cell.mapToItem(root, point))
            }
        }
    }
    ShadedLabel {
        visible: root.windowCount === 0
        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.round(root.windowsTop + (root.room.height - root.windowsTop) * Theme.overviewEmptyPlace)
        text: qsTr("No window on this desktop")
        size: Theme.overviewEmptySize * Theme.textFactor
        weight: 600
    }

    Flickable {
        id: strip

        x: root.room.x
        y: root.room.y + Theme.overviewStripTop
        width: root.room.width
        height: line.height
        contentWidth: Math.max(width, line.width)
        contentHeight: height
        interactive: line.width > width
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: interactive
        Accessible.role: Accessible.Grouping
        Accessible.name: qsTr("Virtual desktops")

        Item {
            id: line

            x: Math.max(0, (strip.width - width) / 2)
            width: row.width + 2 * Theme.overviewStripSidePadding
            height: row.y + row.height + Theme.overviewStripBottomPadding

            Row {
                id: row

                x: Theme.overviewStripSidePadding
                y: Theme.overviewStripTopPadding
                spacing: Theme.overviewStripGap

                Repeater {
                    id: places

                    model: root.desktops
                    onItemRemoved: (index, item) => root.leave(places, index, (item as OverviewDesktop).button)

                    OverviewDesktop {
                        id: place

                        miniature: root.miniature
                        wallpaper: root.wallpaperOf(entry.id)
                        removable: places.count > 1
                        aimedAt: root.drag.active && root.drag.target === entry.id
                        edited: root.edited === entry.id
                        onChosen: root.desktopChosen(entry.id)
                        onRemovalRequested: {
                            if (removable) {
                                root.desktopRemoved(entry.id)
                            }
                        }
                        onRenameRequested: root.edited = entry.id
                        onRenamed: name => {
                            root.edited = ""
                            place.button.forceActiveFocus(Qt.OtherFocusReason)
                            if (name.trim() !== "" && name !== entry.name) {
                                root.desktopRenamed(entry.id, name)
                            }
                        }
                        onMenuRequested: point => root.desktopMenuRequested(entry, place.mapToItem(root, point))

                        Connections {
                            target: place.button
                            function onActiveFocusChanged() {
                                if (place.button.activeFocus) {
                                    root.showInStrip(place)
                                }
                            }
                        }
                    }
                }
                T.AbstractButton {
                    id: add

                    readonly property bool aimedAt: root.drag.active && root.drag.target === "new"

                    width: Math.min(root.miniature.width, Theme.overviewAddMaximumWidth)
                    height: root.miniature.height
                    scale: aimedAt ? Theme.overviewDropScale : 1
                    hoverEnabled: true
                    focusPolicy: Qt.StrongFocus
                    text: qsTr("New desktop")
                    Accessible.name: text
                    onClicked: root.desktopAdded()
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            root.showInStrip(add)
                        }
                    }
                    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
                    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

                    Behavior on scale {
                        enabled: Theme.motionEnabled
                        NumberAnimation {
                            duration: Theme.liftDuration
                            easing.type: Easing.BezierSpline
                            easing.bezierCurve: Theme.easingCurve
                        }
                    }

                    background: Rectangle {
                        radius: Theme.overviewDesktopRadius
                        color: add.aimedAt ? "transparent" : add.hovered ? Theme.overviewAddLitFill : Theme.overviewAddFill

                        InnerLine {
                            visible: !add.aimedAt
                            border.pixelAligned: false
                            border.width: Theme.overviewAddLine
                            border.color: Theme.overviewDesktopLine
                        }
                        Rectangle {
                            visible: add.aimedAt
                            anchors.fill: parent
                            anchors.margins: -border.width
                            radius: parent.radius + border.width
                            color: "transparent"
                            border.width: Theme.overviewDropLine
                            border.color: Theme.accent
                        }
                        Rectangle {
                            visible: add.aimedAt
                            anchors.fill: parent
                            anchors.margins: -2 * border.width
                            radius: parent.radius + 2 * border.width
                            color: "transparent"
                            border.width: Theme.overviewDropLine
                            border.color: Theme.overviewDropOuterLine
                        }
                        FocusRing {
                            byKeyboard: add.visualFocus
                            focused: add.activeFocus
                            controlRadius: Theme.overviewDesktopRadius
                            line: Theme.overviewInk
                        }
                    }
                    contentItem: Item {
                        Column {
                            anchors.centerIn: parent
                            spacing: Theme.overviewAddSpacing

                            Icon {
                                anchors.horizontalCenter: parent.horizontalCenter
                                name: "plus"
                                iconSize: Theme.iconSize
                                iconColor: Theme.overviewInk
                            }
                            ShadedLabel {
                                text: add.text
                                shade: Theme.textShadeOverFill
                                size: Theme.f1
                                weight: 600
                                Accessible.ignored: true
                            }
                        }
                    }
                }
            }
        }
    }
    // @keyframes pop-in and fade of design/orla-kit.css.
    ParallelAnimation {
        id: appears

        NumberAnimation {
            targets: [strip, tools, windowArea]
            property: "opacity"
            from: Theme.motionEnabled ? 0 : 1
            to: 1
            duration: Theme.fadeDuration
        }
        NumberAnimation {
            target: line
            property: "y"
            from: Theme.motionEnabled ? -Theme.overviewStripRise : 0
            to: 0
            duration: Theme.mediumDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
        NumberAnimation {
            target: line
            property: "scale"
            from: Theme.motionEnabled ? Theme.popScale : 1
            to: 1
            duration: Theme.mediumDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
    }
    Glass {
        id: tools

        x: Math.round(root.room.x + root.room.width / 2 - width / 2)
        y: root.room.y + root.room.height - Theme.overviewToolsBottom
        width: buttons.width + 2 * Theme.islandPadding
        height: Theme.islandHeight
        radius: Theme.islandRadius
        Accessible.role: Accessible.ToolBar
        Accessible.name: qsTr("Arrange the windows")

        // The compositor lets the pointer through to what is behind, which would close the overview.
        MouseArea { anchors.fill: parent }
        component Tool: BarButton {
            property int least: 1

            focusPolicy: Qt.StrongFocus
            enabled: root.windowCount >= least
            opacity: enabled ? 1 : Theme.disabledOpacity
            layer.enabled: !enabled
        }
        Row {
            id: buttons

            x: Theme.islandPadding
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.islandSpacing

            Tool {
                symbol: "grid"
                text: qsTr("In a grid")
                least: root.arranges ? 1 : 32767
                onClicked: root.arranged("grid")
            }
            Tool {
                symbol: "halfL"
                text: qsTr("Side by side")
                least: root.arranges ? 1 : 32767
                onClicked: root.arranged("columns")
            }
            Tool {
                symbol: "windows"
                text: qsTr("In cascade")
                least: root.arranges ? 1 : 32767
                onClicked: root.arranged("cascade")
            }
            Tool {
                symbol: "x"
                text: qsTr("Close all")
                onClicked: root.allClosed()
            }
        }
    }
    Glass {
        id: ghost

        visible: root.drag.active
        x: Math.round(root.drag.point.x - root.origin.x + Theme.draggedOffset.x)
        y: Math.round(root.drag.point.y - root.origin.y + Theme.draggedOffset.y)
        width: Theme.draggedPadding + Theme.draggedIconSize + Theme.draggedSpacing + ghostName.width + Theme.draggedEndPadding
        height: Theme.draggedIconSize + 2 * Theme.draggedVerticalPadding
        radius: Theme.draggedRadius

        AppEntryIcon {
            x: Theme.draggedPadding
            anchors.verticalCenter: parent.verticalCenter
            entry: root.drag.window.application
            iconSize: Theme.draggedIconSize
        }
        Label {
            id: ghostName

            x: Theme.draggedPadding + Theme.draggedIconSize + Theme.draggedSpacing
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, Theme.draggedNameWidth)
            text: root.drag.window.title
            weight: 550
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
}
