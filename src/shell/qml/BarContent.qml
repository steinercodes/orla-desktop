pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Orla
import Orla.Services
import Orla.Shell

// The bar: .strip and .isl of design/orla-kit.css, in three islands, one floating strip or one full strip. It only has
// what already works (decision 1A of spec 0012).
FocusScope {
    id: root

    required property screenLayout metrics
    required property var desktops
    required property int desktopCount
    required property string currentDesktop
    // Of the application in use, or empty.
    required property string applicationName
    required property string time
    required property string date
    property bool showsMenus: true
    property bool showsDate: true
    property bool showsDesktops: true
    property bool overviewOpen: false
    // The menu that is open now: "system", "application", "go", "window" or "help".
    property string openedMenu: ""
    property alias stateButton: states
    // The state of the computer, on the button of the quick panel.
    required property list<string> stateSymbols
    // In percent, or -1 without one.
    property int battery: -1
    property bool charging: false
    property bool showsPercent: false
    property bool quickOpen: false
    property bool calendarOpen: false
    // Notices that nobody read, and whether they arrive in silence.
    property int unread: 0
    property bool quiet: false
    readonly property Item calendarButton: timeButton

    readonly property bool islands: metrics.barStyle === "islands"
    readonly property bool full: metrics.barStyle === "full"
    readonly property int radius: full ? 0 : Theme.islandRadius
    // What is visible, for the pointer and for the glass.
    readonly property list<rect> areas: islands
        ? [leftIsland, middleIsland, rightIsland].filter(island => island.visible).map(island => Qt.rect(island.x, island.y, island.width, island.height))
        : [Qt.rect(strip.x, strip.y, strip.width, strip.height)]

    signal menuRequested(kind: string, item: Item)
    signal barMenuRequested(point: point)
    signal tapped()
    signal desktopChosen(desktop: string)
    signal desktopStepped(step: int)
    signal desktopMenuRequested(desktop: desktopInfo, item: Item)
    signal overviewRequested()
    signal quickRequested(item: Item)
    signal calendarRequested(item: Item)
    signal volumeStepped(step: int)

    function moveFocus(forward) {
        const next = root.Window.activeFocusItem?.nextItemInFocusChain(forward)
        next?.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
    }
    function focusFirst() {
        systemButton.forceActiveFocus(Qt.TabFocusReason)
    }

    component Island: Item {
        default property alias content: row.data

        width: row.implicitWidth + 2 * Theme.islandPadding
        height: Theme.islandHeight
        y: root.full ? 0 : root.metrics.barPosition === "bottom" ? root.height - Theme.barOffset - height : Theme.barOffset

        Glass {
            anchors.fill: parent
            visible: root.islands
            radius: Theme.islandRadius
        }
        Row {
            id: row

            x: Theme.islandPadding
            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.islandSpacing
        }
    }
    component MenuButton: BarButton {
        required property string kind

        opened: root.openedMenu === kind
        Accessible.role: Accessible.ButtonMenu
        onClicked: root.menuRequested(kind, this)
        // With a menu open, the pointer goes from one to the other without another click.
        onHoveredChanged: {
            if (hovered && root.openedMenu !== "" && !opened) {
                root.menuRequested(kind, this)
            }
        }
    }

    Accessible.role: Accessible.ToolBar
    Accessible.name: qsTr("Bar")
    Keys.onLeftPressed: moveFocus(false)
    Keys.onRightPressed: moveFocus(true)

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: eventPoint => root.barMenuRequested(eventPoint.position)
    }
    TapHandler { onTapped: root.tapped() }
    Glass {
        id: strip

        readonly property int margin: root.full ? 0 : Theme.barMargin

        visible: !root.islands
        strip: root.full
        radius: root.radius
        x: margin
        width: root.width - 2 * margin
        height: Theme.islandHeight
        y: leftIsland.y
    }

    Island {
        id: leftIsland

        // What a long name leaves for the others, up to the time in the middle.
        readonly property real nameRoom: middleIsland.x - Theme.barMargin - x - 2 * Theme.islandPadding
            - [systemButton, goButton, windowButton, helpButton].reduce((sum, button) => sum + (button.visible ? button.width + Theme.islandSpacing : 0), 0)

        x: root.full ? Theme.fullBarPadding : Theme.barMargin

        MenuButton {
            id: systemButton

            kind: "system"
            text: qsTr("Orla menu")
            leftPadding: Theme.systemButtonPadding
            rightPadding: Theme.systemButtonPadding
            focus: true
            contentItem: Item {
                implicitWidth: Theme.systemIconSize

                Shape {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 24
                    height: 24
                    scale: Theme.systemIconSize / width
                    transformOrigin: Item.Left
                    preferredRendererType: Theme.shapeRenderer

                    ShapePath {
                        strokeColor: Theme.accent
                        strokeWidth: Theme.systemIconStroke
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        PathSvg { path: "M3.5 9c2.8-2.7 5.7-2.7 8.5 0s5.7 2.7 8.5 0M3.5 15.5c2.8-2.7 5.7-2.7 8.5 0s5.7 2.7 8.5 0" }
                    }
                }
            }
        }
        MenuButton {
            kind: "application"
            text: root.applicationName === "" ? qsTr("Desktop") : root.applicationName
            weight: 700
            mostText: Math.max(Theme.systemIconSize, leftIsland.nameRoom - leftPadding - rightPadding)
        }
        MenuButton {
            id: goButton

            kind: "go"
            visible: root.showsMenus
            text: qsTr("Go")
        }
        MenuButton {
            id: windowButton

            kind: "window"
            visible: root.showsMenus
            text: qsTr("Window")
        }
        MenuButton {
            id: helpButton

            kind: "help"
            visible: root.showsMenus
            text: qsTr("Help")
        }
    }
    Island {
        id: middleIsland

        x: Math.round((root.width - width) / 2)

        BarButton {
            id: timeButton

            text: qsTr("Calendar and notices")
            opened: root.calendarOpen
            Accessible.role: Accessible.ButtonMenu
            Accessible.description: [root.showsDate ? qsTr("%1, %2").arg(root.date).arg(root.time) : root.time,
                ...(root.unread > 0 ? [NoticeNames.unread(root.unread)] : []),
                ...(root.quiet ? [qsTr("Do not disturb is on.")] : [])].join(". ")
            onClicked: root.calendarRequested(this)
            contentItem: Item {
                implicitWidth: parts.implicitWidth

                Row {
                    id: parts

                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Theme.islandButtonGap

                    Item {
                        anchors.verticalCenter: parent.verticalCenter
                        // So that the bell beside it is on whole pixels, and sharp.
                        implicitWidth: Math.ceil(when.implicitWidth)
                        implicitHeight: when.implicitHeight

                        Row {
                            id: when

                            spacing: Theme.islandButtonGap

                            Label {
                                visible: root.showsDate
                                text: root.date
                                color: Theme.ink2
                                Accessible.ignored: true
                            }
                            Label {
                                text: root.time
                                weight: 650
                                tabularDigits: true
                                Accessible.ignored: true
                            }
                        }
                    }
                    // In the prototype it is a button on the right, for the same panel. The owner of the design brought it here.
                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        name: root.quiet ? "bellOff" : "bell"
                        iconSize: Theme.iconSize
                        iconColor: Theme.ink
                    }
                    Badge {
                        anchors.verticalCenter: parent.verticalCenter
                        count: root.unread
                    }
                }
            }
        }
    }
    Island {
        id: rightIsland

        x: root.width - width - (root.full ? Theme.fullBarPadding : Theme.barMargin)

        Pager {
            visible: root.showsDesktops && root.desktopCount > 1
            desktops: root.desktops
            current: root.currentDesktop
            onChosen: desktop => root.desktopChosen(desktop)
            onStepped: step => root.desktopStepped(step)
            onMenuRequested: (desktop, item) => root.desktopMenuRequested(desktop, item)
        }
        BarButton {
            symbol: "windows"
            showsText: false
            text: qsTr("Overview of the windows")
            opened: root.overviewOpen
            onClicked: root.overviewRequested()
        }
        StateButton {
            id: states

            symbols: root.stateSymbols
            battery: root.battery
            charging: root.charging
            showsPercent: root.showsPercent
            opened: root.quickOpen
            onClicked: root.quickRequested(this)
            onVolumeStepped: step => root.volumeStepped(step)
        }
    }
}
