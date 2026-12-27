pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Shell

// Four things that make Orla quick to use. Each one can be tried right here.
WelcomePage {
    id: root

    property bool triedMenu: false
    property bool triedOverview: false
    readonly property int done: [menu, snap, overview, click].filter(move => move.done).length

    title: qsTr("Four moves to remember")
    note: done === 4 ? qsTr("That is it. You already know the essential.") : qsTr("Try them right here: press the keys, drag the window and use the right button.")

    // What a small desktop has: a window, a menu.
    component Pane: Rectangle {
        radius: 4
        color: Theme.sheet
        border.width: 1
        border.color: Theme.line2
    }
    component WindowPane: Pane {
        property color mark: Theme.accent

        Rectangle {
            x: 5
            y: 5
            width: Math.min(18, parent.width * .3)
            height: 3
            radius: 1.5
            color: parent.mark
        }
        Rectangle {
            x: 5
            y: 13
            width: parent.width - 2 * x
            height: 2
            radius: 1
            color: Theme.line2
        }
        Rectangle {
            x: 5
            y: 19
            width: (parent.width - 2 * x) * .7
            height: 2
            radius: 1
            color: Theme.line2
        }
    }
    component Pointer: Icon {
        name: "mouse"
        iconSize: 20
        iconColor: Theme.lockInk
        filled: false
    }

    CardGrid {
        width: parent.width
        minimumWidth: Theme.welcomeMoveMinimumWidth
        Accessible.name: root.title

        WelcomeMove {
            id: menu

            here: root.here
            done: root.triedMenu
            keys: [qsTr("Super")]
            title: qsTr("Find anything")
            note: qsTr("Press the key with the symbol of Windows and write the name of an application or a file.")

            Pane {
                id: launcher

                readonly property real open: menu.between(.12, .24) * (1 - menu.between(.88, .96))

                anchors.centerIn: parent
                width: menu.stage.width * .62
                height: menu.stage.height * .68
                radius: 7
                opacity: open
                scale: menu.mix(.9, 1, open)

                Rectangle {
                    x: 7
                    y: 7
                    width: parent.width - 2 * x
                    height: 9
                    radius: 4.5
                    color: Theme.fill2

                    // What the person writes.
                    Rectangle {
                        x: 4
                        anchors.verticalCenter: parent.verticalCenter
                        width: (parent.width * .4) * menu.between(.32, .55)
                        height: 3
                        radius: 1.5
                        color: Theme.accent
                    }
                }
                Grid {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 23
                    columns: 4
                    spacing: 6

                    Repeater {
                        model: 8

                        Rectangle {
                            required property int index

                            width: 13
                            height: 13
                            radius: 4
                            color: Theme.accentColor(Theme.accentIds[(index * 5 + 2) % 6])
                            // The first one is what was looked for.
                            opacity: index === 0 ? 1 : menu.mix(1, .22, menu.between(.4, .6))
                        }
                    }
                }
            }
        }
        WelcomeMove {
            id: snap

            property bool held: false
            property bool rightHalf: false
            // Where the window that is held would go: -1 to the left, 1 to the right.
            readonly property int side: !held ? 0 : dragged.x < stage.width * .12 ? -1
                : dragged.x > stage.width * .88 - dragged.width ? 1 : 0

            here: root.here
            title: qsTr("Divide the screen")
            note: qsTr("Drag a window to one side, and it takes that half.")

            // Where it is going to be.
            Rectangle {
                x: snap.side > 0 ? snap.stage.width - width - 4 : 4
                y: 4
                width: snap.stage.width / 2 - 6
                height: snap.stage.height - 8
                radius: 5
                color: Theme.selection2
                border.width: 1
                border.color: Theme.accent
                opacity: snap.done ? 0 : snap.held ? Math.abs(snap.side)
                    : snap.between(.34, .42) * (1 - snap.between(.5, .56))
            }
            WindowPane {
                id: dragged

                readonly property real moved: snap.between(.12, .42)
                readonly property real taken: snap.done ? 1 : snap.held ? 0 : snap.between(.5, .6) * (1 - snap.between(.9, .98))
                readonly property real restX: snap.stage.width * .42
                readonly property real restY: snap.stage.height * .26
                readonly property real back: snap.between(.9, .98)

                width: snap.mix(snap.stage.width * .44, snap.stage.width / 2 - 6, taken)
                height: snap.mix(snap.stage.height * .5, snap.stage.height - 8, taken)

                x: snap.held ? Math.max(0, Math.min(snap.stage.width - width, restX + drag.activeTranslation.x))
                    : snap.done ? (snap.rightHalf ? snap.stage.width - width - 4 : 4)
                    : snap.mix(snap.mix(restX, 4, moved), restX, back)
                y: snap.held ? Math.max(0, Math.min(snap.stage.height - height, restY + drag.activeTranslation.y))
                    : snap.done ? 4 : snap.mix(snap.mix(restY, 4, taken), restY, back)
            }
            hands: [
                HoverHandler {
                    enabled: !snap.done
                    cursorShape: drag.active ? Qt.ClosedHandCursor : Qt.OpenHandCursor
                },
                DragHandler {
                    id: drag

                    enabled: !snap.done
                    target: null
                    onActiveChanged: {
                        if (active) {
                            snap.held = true
                        } else {
                            snap.rightHalf = snap.side > 0
                            snap.done = snap.side !== 0
                            snap.held = false
                        }
                    }
                }
            ]
        }
        WelcomeMove {
            id: overview

            here: root.here
            done: root.triedOverview
            keys: Shortcuts.text("overview").split(" ").filter(Boolean).map(key => key === "Meta" ? qsTr("Super") : key)
            title: qsTr("See everything")
            note: qsTr("All of your windows and desktops, side by side.")

            Rectangle {
                anchors.fill: parent
                color: Theme.overviewVeil
                opacity: windows.apart
            }
            Repeater {
                id: windows

                readonly property real apart: overview.between(.16, .36) * (1 - overview.between(.86, .97))

                model: [["mare", .16, .2, .5, .54, .1, .3], ["coral", .34, .3, .48, .5, .39, .3], ["ceu", .24, .4, .52, .46, .68, .3]]

                WindowPane {
                    required property var modelData

                    mark: Theme.accentColor(modelData[0])
                    x: overview.stage.width * overview.mix(modelData[1], modelData[5], windows.apart)
                    y: overview.stage.height * overview.mix(modelData[2], modelData[6], windows.apart)
                    width: overview.stage.width * overview.mix(modelData[3], .23, windows.apart)
                    height: overview.stage.height * overview.mix(modelData[4], .4, windows.apart)
                }
            }
        }
        WelcomeMove {
            id: click

            property point spot: Qt.point(stage.width * .3, stage.height * .26)

            here: root.here
            title: qsTr("Ask with the right button")
            note: qsTr("On almost anything, it shows what can be done there.")

            hands: TapHandler {
                acceptedButtons: Qt.RightButton
                onTapped: eventPoint => {
                    click.spot = Qt.point(Math.min(eventPoint.position.x, click.stage.width - choices.width - 4),
                        Math.min(eventPoint.position.y, click.stage.height - choices.height - 4))
                    click.done = true
                }
            }

            Rectangle {
                readonly property real wave: click.between(.2, .42)

                x: click.spot.x - width / 2
                y: click.spot.y - height / 2
                width: 34 * wave
                height: width
                radius: width / 2
                visible: !click.done
                color: "transparent"
                border.width: 2
                border.color: Theme.lockInk
                opacity: wave > 0 ? 1 - wave : 0
            }
            Pointer {
                visible: !click.done
                x: click.spot.x - 10 + (1 - click.between(.02, .18)) * 26
                y: click.spot.y - 10 + (1 - click.between(.02, .18)) * 30
            }
            Pane {
                id: choices

                readonly property real open: click.done ? 1 : click.between(.26, .36) * (1 - click.between(.88, .96))

                x: click.spot.x
                y: click.spot.y
                width: click.stage.width * .42
                height: rows.height + 10
                radius: 6
                opacity: open
                scale: click.mix(.9, 1, open)
                transformOrigin: Item.TopLeft

                Column {
                    id: rows

                    x: 6
                    y: 5
                    width: parent.width - 2 * x
                    spacing: 5

                    Repeater {
                        model: [.8, .55, .7, .45]

                        Rectangle {
                            required property real modelData
                            required property int index

                            width: rows.width * modelData
                            height: 4
                            radius: 2
                            color: index === 0 ? Theme.accent : Theme.line2
                        }
                    }
                }
            }
        }
    }
}
