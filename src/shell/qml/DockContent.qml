pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files
import Orla.Services
import Orla.Shell

// The dock: .dock of design/orla-kit.css. It fills an edge of the screen, and "area" is the visible part. Without a bar
// it also has the virtual desktops and the time.
FocusScope {
    id: root

    required property screenLayout metrics
    required property var entries
    required property var desktops
    required property int desktopCount
    required property string currentDesktop
    required property string time
    required property string date
    property bool magnifies: true
    property bool showsDate: true
    property bool showsDesktops: true
    property bool hidden: false
    property bool overviewOpen: false
    property alias stateButton: states
    // From the edge of the monitor, for the panels beside a vertical dock.
    readonly property int panelInset: metrics.dockThickness + (floating ? Theme.floatingDockPanelGap : Theme.edgeDockPanelGap)
    // The state of the computer, on the button of the quick panel, for a dock without a bar.
    required property list<string> stateSymbols
    // In percent, or -1 without one.
    property int battery: -1
    property bool charging: false
    property bool quickOpen: false
    property bool calendarOpen: false
    property bool sessionOpen: false
    // Notices that nobody read.
    property int unread: 0
    readonly property Item calendarButton: timeButton
    // Of the entries that are a window with its name.
    property int labelledCount: 0
    // The names of the icons: how wide one may be, and how wide the widest one is.
    property real tipLimit: Infinity
    property real widestEntryTip: 0
    readonly property real widestTip: Math.max(launcher.tipWidth, trash.tipWidth, widestEntryTip)

    readonly property bool vertical: metrics.vertical
    readonly property string side: metrics.dockPosition
    readonly property bool floating: metrics.dockStyle === "float"
    // The bar only takes space from a dock on its own edge, or from a vertical one.
    readonly property int barAbove: !metrics.joined && metrics.barPosition === "top" ? metrics.barHeight : 0
    readonly property int barBelow: !metrics.joined && metrics.barPosition === "bottom" ? metrics.barHeight : 0
    readonly property int margin: floating ? Theme.dockMargin : 0
    readonly property rect area: Qt.rect(dock.x, dock.y, dock.width, dock.height)
    readonly property int radius: floating ? Theme.dockRadius : 0
    // A dock that hides waits for the end of a drag.
    readonly property bool hovered: over.hovered || dragging || whole.containsDrag || bin.containsDrag
    property bool dragging: false

    signal used(entry: appEntry)
    signal launcherRequested()
    signal trashRequested()
    signal trashMenuRequested(point: point)
    signal entryMenuRequested(entry: appEntry, point: point)
    signal menuRequested(point: point)
    // To the place before another one, or to the end when that is empty.
    signal pinMoved(pin: string, next: string)
    signal desktopChosen(desktop: string)
    signal desktopStepped(step: int)
    signal desktopMenuRequested(desktop: desktopInfo, item: Item)
    signal overviewRequested()
    signal quickRequested(item: Item)
    signal calendarRequested(item: Item)
    signal sessionRequested(item: Item)
    signal volumeStepped(step: int)

    // Where something of it is while it is not hidden.
    function atRest(area) {
        const away = side === "left" || side === "top" ? dock.slide : -dock.slide
        return vertical ? Qt.rect(area.x + away, area.y, area.width, area.height) : Qt.rect(area.x, area.y + away, area.width, area.height)
    }
    function moveFocus(forward) {
        const next = root.Window.activeFocusItem?.nextItemInFocusChain(forward)
        next?.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
    }
    function focusFirst() {
        launcher.forceActiveFocus(Qt.TabFocusReason)
    }
    function items() {
        const all = [launcher]
        for (let i = 0; i < applications.count; ++i) {
            all.push(applications.itemAt(i))
        }
        all.push(trash)
        return all.filter(item => item !== null)
    }
    // The application or the trash at this point, or nothing.
    function itemAt(point) {
        return items().find(item => item !== launcher && item.contains(item.mapFromItem(root, point))) ?? null
    }
    // dockMove of design/Main.dc.html.
    function magnify(position) {
        for (const item of items()) {
            const center = item.mapToItem(root, item.width / 2, item.height / 2)
            const distance = Math.abs(vertical ? position.y - center.y : position.x - center.x)
            const near = Math.max(0, 1 - distance / (metrics.iconSize * Theme.dockMagnificationReach))
            item.magnification = 1 + Theme.dockMagnification * near * near * (3 - 2 * near)
        }
    }
    // dockGrab of design/Main.dc.html: the icon takes the place under the pointer at once, and the others make room.
    function pinned() {
        return items().filter(item => item.entry.pinned && !item.labelled)
    }
    function drag(item, point) {
        const others = pinned().filter(other => other !== item)
        const next = others.find(other => {
            const center = other.mapToItem(root, other.width / 2, other.height / 2)
            return vertical ? center.y > point.y : center.x > point.x
        })
        if (pinned()[pinned().indexOf(item) + 1] !== next) {
            pinMoved(item.entry.pin, next?.entry.pin ?? "")
        }
    }
    // The same with the keyboard.
    function step(item, forward) {
        const all = pinned()
        const place = all.indexOf(item)
        if (place >= 0 && all[place + (forward ? 1 : -1)]) {
            pinMoved(item.entry.pin, all[place + (forward ? 2 : -1)]?.entry.pin ?? "")
        }
    }
    function rest() {
        items().forEach(item => item.magnification = 1)
    }

    // Where something of this length starts, between two limits and as the dock is aligned.
    function aligned(from, to, length, padding) {
        return metrics.dockAlignment === "start" ? from + padding
            : metrics.dockAlignment === "end" ? to - length - padding
            : from + Math.round((to - from - length) / 2)
    }

    component Separator: Item {
        readonly property real length: root.metrics.iconSize * Theme.dockSeparatorLength

        width: root.vertical ? root.metrics.iconSize : 1 + 2 * Theme.dockSeparatorMargin
        height: root.vertical ? 1 + 2 * Theme.dockSeparatorMargin : root.metrics.iconSize

        Rectangle {
            anchors.centerIn: parent
            width: root.vertical ? parent.length : 1
            height: root.vertical ? 1 : parent.length
            color: Theme.line2
        }
    }

    Accessible.role: Accessible.ToolBar
    Accessible.name: qsTr("Dock")
    Keys.onLeftPressed: moveFocus(false)
    Keys.onUpPressed: moveFocus(false)
    Keys.onRightPressed: moveFocus(true)
    Keys.onDownPressed: moveFocus(true)

    Glass {
        id: dock

        readonly property int from: root.vertical ? root.barAbove : 0
        readonly property int to: root.vertical ? root.height - root.barBelow : root.width
        readonly property int padding: root.floating || root.vertical ? Theme.dockLongPadding : Theme.edgeDockLongPadding
        readonly property real contentLength: (root.vertical ? row.implicitHeight : row.implicitWidth) + 2 * padding
            + (system.visible && root.floating ? Theme.dockSpacing + Theme.dockStateGap + system.length : 0)
        // A vertical dock has the same padding on both sides, but at least the width of the time.
        readonly property int restingThickness: root.vertical && !root.metrics.joined
            ? root.metrics.iconSize + 2 * Theme.dockPadding : root.metrics.dockThickness
        readonly property real thickness: restingThickness
            + Math.max(0, (root.vertical ? row.implicitWidth : row.implicitHeight) - root.metrics.iconSize)
        readonly property real length: root.floating ? contentLength : to - from
        // As in the prototype, where only the middle of a vertical dock is rounded.
        readonly property real middle: root.vertical ? Math.round((from + to) / 2) : (from + to) / 2
        readonly property real place: root.metrics.dockAlignment === "center" ? Math.round(middle - length / 2)
            : root.aligned(from, to, length, Theme.dockMargin)
        readonly property real start: root.floating ? place : from
        readonly property real shift: root.hidden ? thickness + Theme.dockHiddenOffset + root.margin : 0
        property real slide: shift

        strip: !root.floating
        radius: root.radius
        width: root.vertical ? thickness : length
        height: root.vertical ? length : thickness
        x: root.side === "left" ? root.margin - slide : root.side === "right" ? root.width - width - root.margin + slide : start
        y: root.side === "top" ? root.margin + root.barAbove - slide
            : root.side === "bottom" ? root.height - height - root.margin - root.barBelow + slide : start

        Behavior on slide {
            enabled: Theme.motionEnabled
            NumberAnimation {
                duration: Theme.dockSlideDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easingCurve
            }
        }
        HoverHandler {
            id: over

            onPointChanged: {
                if (hovered && root.magnifies && !root.metrics.dockLabels && !root.dragging) {
                    root.magnify(dock.mapToItem(root, point.position))
                }
            }
            onHoveredChanged: {
                if (!hovered) {
                    root.rest()
                }
            }
        }
        // Here and not in each item, because a handler makes its item take all the buttons of the mouse.
        DragHandler {
            id: grab

            // The item under the press, when it can be moved.
            property Item held: null

            target: null
            dragThreshold: held ? Theme.dockDragThreshold : 32767
            xAxis.enabled: !root.vertical
            yAxis.enabled: root.vertical
            onActiveChanged: {
                root.dragging = active
                if (active) {
                    root.rest()
                }
            }
            onCentroidChanged: {
                if (!active) {
                    const item = root.itemAt(root.mapFromItem(null, centroid.scenePressPosition))
                    held = root.pinned().includes(item) ? item : null
                } else if (held) {
                    root.drag(held, root.mapFromItem(null, centroid.scenePosition))
                }
            }
        }
        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: eventPoint => {
                const point = dock.mapToItem(root, eventPoint.position)
                const item = root.itemAt(point)
                if (item === trash) {
                    root.trashMenuRequested(point)
                } else if (item) {
                    root.entryMenuRequested(item.entry, point)
                } else {
                    root.menuRequested(point)
                }
            }
        }

        Grid {
            id: row

            readonly property real length: root.vertical ? implicitHeight : implicitWidth
            // In a dock from edge to edge the icons follow the alignment, away from the state of the system.
            readonly property real place: root.floating ? dock.padding
                : root.aligned(0, dock.length - (root.metrics.dockAlignment === "end" && system.visible ? system.length + 2 * dock.padding : 0), length, dock.padding)
            readonly property real start: dock.x + x
            // The icons rest on the side of the edge, and grow away from it.
            readonly property real inner: root.vertical || !root.floating
                ? (dock.restingThickness - root.metrics.iconSize) / 2 : Theme.dockLongPadding

            columns: root.vertical ? 1 : applications.count + 4
            spacing: Theme.dockSpacing
            horizontalItemAlignment: root.side === "left" ? Grid.AlignLeft : root.side === "right" ? Grid.AlignRight : Grid.AlignHCenter
            verticalItemAlignment: root.side === "top" ? Grid.AlignTop : root.side === "bottom" ? Grid.AlignBottom : Grid.AlignVCenter
            x: !root.vertical ? place : root.side === "left" ? inner : dock.width - width - inner
            y: root.vertical ? place : root.side === "top" ? inner : dock.height - height - inner

            // .dk.lbl: windows with their names share what is left, down to a minimum.
            readonly property int windows: root.metrics.dockLabels ? root.labelledCount : 0
            readonly property real windowRoom: dock.length - 2 * dock.padding
                - (system.visible ? system.length + Theme.dockStateMargin : 0) - 2 * separator.width
                - (applications.count + 2 - windows) * root.metrics.iconSize - (applications.count + 3) * spacing
            readonly property real windowWidth: windows === 0 ? Theme.labelledItemWidth
                : Math.max(Theme.labelledItemMinimumWidth, Math.min(Theme.labelledItemWidth, Math.floor(windowRoom / windows)))

            DockItem {
                id: launcher

                side: root.side
                iconSize: root.metrics.iconSize
                place: row.start + x
                edgeLength: root.width
                tipLimit: root.tipLimit
                text: qsTr("Applications")
                focus: true
                marked: false
                Accessible.name: qsTr("Applications menu")
                onClicked: root.launcherRequested()
                picture: AppIcon {
                    name: "launcher"
                    iconSize: launcher.width
                }
            }
            Separator { id: separator }
            Repeater {
                id: applications

                function measure() {
                    let windows = 0
                    let widest = 0
                    for (let i = 0; i < count; ++i) {
                        const item = itemAt(i) as DockItem
                        windows += item?.labelled ? 1 : 0
                        widest = Math.max(widest, item?.tipWidth ?? 0)
                    }
                    root.labelledCount = windows
                    root.widestEntryTip = widest
                }

                model: root.entries
                onItemAdded: Qt.callLater(measure)
                onItemRemoved: Qt.callLater(measure)

                DockItem {
                    id: item

                    required property var model

                    entry: model.entry
                    side: root.side
                    iconSize: root.metrics.iconSize
                    windowWidth: row.windowWidth
                    place: row.start + x
                    edgeLength: root.width
                    tipLimit: root.tipLimit
                    onTipWidthChanged: Qt.callLater(applications.measure)
                    onClicked: root.used(entry)
                    Keys.onPressed: event => {
                        const forward = event.key === Qt.Key_Right || event.key === Qt.Key_Down
                        const back = event.key === Qt.Key_Left || event.key === Qt.Key_Up
                        event.accepted = (forward || back) && event.modifiers === Qt.ControlModifier
                        if (event.accepted) {
                            root.step(item, forward)
                        }
                    }
                    Keys.onMenuPressed: root.entryMenuRequested(entry, item.mapToItem(root, item.width / 2, 0))
                    picture: AppEntryIcon {
                        entry: item.entry
                        iconSize: item.labelled ? item.iconSize * Theme.labelledIconScale : item.width
                    }
                }
            }
            Separator {}
            DockItem {
                id: trash

                side: root.side
                iconSize: root.metrics.iconSize
                place: row.start + x
                edgeLength: root.width
                tipLimit: root.tipLimit
                text: TrashCan.count > 0 ? qsTr("Trash (%1)").arg(TrashCan.count) : qsTr("Trash")
                marked: false
                Accessible.name: qsTr("Trash")
                Accessible.description: TrashCan.count > 0 ? FileTexts.items(TrashCan.count) : qsTr("Empty")
                onClicked: root.trashRequested()
                Keys.onMenuPressed: root.trashMenuRequested(trash.mapToItem(root, trash.width / 2, 0))
                picture: [
                    AppIcon {
                        name: TrashCan.count > 0 ? "trash-full" : "trash"
                        iconSize: trash.width
                    },
                    FolderDrop {
                        id: bin

                        folder: Places.trash
                    }
                ]
            }
        }
        // So that a dock that hides stays while files are dragged over it.
        DropArea {
            id: whole

            z: -1
            anchors.fill: parent
            keys: ["text/uri-list"]
            onEntered: drag => drag.accept(Qt.IgnoreAction)
            onPositionChanged: drag => drag.accept(Qt.IgnoreAction)
        }
        // .dst: what the bar shows, when there is none.
        Grid {
            id: system

            readonly property real length: root.vertical ? implicitHeight : implicitWidth

            visible: root.metrics.joined
            columns: root.vertical ? 1 : 5
            spacing: Theme.dockStateSpacing
            horizontalItemAlignment: Grid.AlignHCenter
            verticalItemAlignment: Grid.AlignVCenter
            x: root.vertical ? (dock.width - width) / 2 : dock.width - width - (root.floating ? dock.padding : Theme.dockStateMargin)
            // Beside the icons, which in a floating dock are not quite in the middle.
            y: root.vertical ? dock.height - height - (root.floating ? dock.padding : Theme.dockStateMargin)
                : (root.side === "top" ? row.inner : dock.height - row.inner - root.metrics.iconSize) + (root.metrics.iconSize - height) / 2

            Pager {
                visible: root.showsDesktops && root.desktopCount > 1 && !root.vertical
                inDock: true
                desktops: root.desktops
                current: root.currentDesktop
                onChosen: desktop => root.desktopChosen(desktop)
                onStepped: step => root.desktopStepped(step)
                onMenuRequested: (desktop, item) => root.desktopMenuRequested(desktop, item)
            }
            IconButton {
                symbol: "windows"
                text: qsTr("Overview of the windows")
                checked: root.overviewOpen
                onClicked: root.overviewRequested()
            }
            StateButton {
                id: states

                inDock: true
                vertical: root.vertical
                symbols: root.stateSymbols
                battery: root.battery
                charging: root.charging
                opened: root.quickOpen
                onClicked: root.quickRequested(this)
                onVolumeStepped: step => root.volumeStepped(step)
            }
            Item {
                id: time

                // Before the time, where there is a row.
                readonly property int gap: root.vertical ? 0 : Theme.dockStateGap

                implicitWidth: gap + timeButton.implicitWidth
                implicitHeight: timeButton.implicitHeight

                BarButton {
                    id: timeButton

                    x: time.gap
                    implicitWidth: root.vertical ? Theme.dockClockWidth : when.implicitWidth + 2 * Theme.islandButtonPadding
                    implicitHeight: root.vertical ? when.implicitHeight + 2 * Theme.dockClockPadding : Theme.islandHeight
                    leftPadding: 0
                    rightPadding: 0
                    text: qsTr("Calendar and notices")
                    opened: root.calendarOpen
                    Accessible.role: Accessible.ButtonMenu
                    Accessible.description: [root.showsDate ? qsTr("%1, %2").arg(root.date).arg(root.time) : root.time,
                        ...(root.unread > 0 ? [NoticeNames.unread(root.unread)] : [])].join(". ")
                    onClicked: root.calendarRequested(this)
                    contentItem: Item {
                        Column {
                            id: when

                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.verticalCenter: parent.verticalCenter

                            // A vertical dock is narrow: "PM" takes a line of its own, and seconds or a large text make it smaller.
                            Label {
                                width: root.vertical ? dock.restingThickness - 2 * Theme.dockClockSidePadding : undefined
                                scale: root.vertical ? Math.min(1, width / Math.max(1, drawnWidth)) : 1
                                horizontalAlignment: root.vertical ? Text.AlignHCenter : Text.AlignLeft
                                x: (when.width - width) / (root.vertical ? 2 : 1)
                                text: root.vertical ? root.time.replace(" ", "\n") : root.time
                                weight: 650
                                leading: 1.2
                                tabularDigits: true
                                Accessible.ignored: true
                            }
                            Label {
                                visible: root.showsDate
                                x: (when.width - width) / (root.vertical ? 2 : 1)
                                text: root.date
                                size: Theme.f0
                                leading: 1.2
                                tabularDigits: true
                                color: Theme.ink2
                                Accessible.ignored: true
                            }
                        }
                    }

                    Badge {
                        x: root.vertical ? parent.width - width : -Theme.dockBadgeOffset
                        y: root.vertical ? -Theme.dockBadgeTop : Theme.dockBadgeTop
                        count: root.unread
                    }
                }
            }
            IconButton {
                symbol: "gear"
                text: qsTr("Session and power")
                checked: root.sessionOpen
                Accessible.role: Accessible.ButtonMenu
                onClicked: root.sessionRequested(this)
            }
        }
    }
}
