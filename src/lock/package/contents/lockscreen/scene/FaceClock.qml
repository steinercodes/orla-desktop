pragma ComponentBehavior: Bound
import QtQuick
import Orla

// The time and the date in the four forms of design/Bloqueio.dc.html.
Column {
    id: root

    required property date now
    required property string shape // "center", "stacked", "corner" or "hands".
    required property size room // Of the screen.

    readonly property string time: LockText.time(now)
    readonly property bool low: room.height <= 640
    readonly property real digitSize: low ? between(70, .11, 120) : between(84, .135, 176)

    function between(least, part, most) {
        return Math.min(most, Math.max(least, room.width * part))
    }

    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("%1. %2").arg(time).arg(LockText.longDate(now))

    component Digits: LockLabel {
        size: root.digitSize
        leading: .92
        letterSpacing: -.05
        tabularDigits: true
        shadowOpacity: .35
        shadowSize: 26
        shadowOffset: 2
    }
    component Day: LockLabel {
        text: LockText.longDate(root.now)
        weight: 550
        shadowOpacity: .5
        shadowSize: 12
    }
    component Gap: Item { width: 1 }

    Day {
        visible: root.shape === "stacked"
        anchors.horizontalCenter: parent.horizontalCenter
        size: root.between(16, .018, 20)
        weight: 600
    }
    Gap {
        visible: root.shape === "stacked"
        height: 12
    }
    Digits {
        visible: root.shape === "stacked"
        anchors.horizontalCenter: parent.horizontalCenter
        text: root.time.split(":").map(part => part.slice(0, 2).padStart(2, "0")).join("\n")
        weight: 700
        leading: .84
        horizontalAlignment: Text.AlignHCenter
    }
    Digits {
        visible: root.shape === "center" || root.shape === "corner"
        text: root.time
        weight: root.shape === "corner" ? 600 : 300
        // An anchor would keep it in the center after the form changes.
        x: root.shape === "corner" ? 0 : (root.width - width) / 2
    }
    Loader {
        anchors.horizontalCenter: parent.horizontalCenter
        active: root.shape === "hands"
        visible: active
        sourceComponent: Item {
            id: dial

            readonly property real unit: width / 200
            readonly property real minutes: root.now.getMinutes()

            component Line: Rectangle {
                id: line

                property real from: 0 // Units from the top of a dial of 200.
                property real to: 0
                property real thickness: 1
                property real turn: 0

                x: (100 - thickness / 2) * dial.unit
                y: (from - thickness / 2) * dial.unit
                width: thickness * dial.unit
                height: (to - from + thickness) * dial.unit
                radius: width / 2
                color: Theme.lockInk
                antialiasing: true
                transform: Rotation {
                    origin.x: line.width / 2
                    origin.y: 100 * dial.unit - line.y
                    angle: line.turn
                }
            }

            implicitWidth: Math.min(270, Math.max(170, root.room.height * .32))
            implicitHeight: implicitWidth

            LayeredShadow {
                anchors.margins: 5 * dial.unit
                radius: width / 2
                // That of the design is of something translucent.
                layers: LockEffects.available
                    ? [{ y: 6, blur: 22, color: Qt.alpha(Theme.lockTextShade, .35 * Theme.lockDial.a) }] : []
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: 5 * dial.unit
                radius: width / 2
                color: Theme.highContrast ? "transparent" : Theme.lockDial
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: 4.25 * dial.unit
                radius: width / 2
                color: "transparent"
                border.width: 1.5 * dial.unit
                border.color: Theme.highContrast ? Theme.lockInk : Qt.alpha(Theme.lockInk, .35)
            }
            Repeater {
                model: 12

                Line {
                    required property int index
                    readonly property bool quarter: index % 3 === 0

                    from: 14
                    to: quarter ? 24 : 19
                    thickness: quarter ? 4 : 2.4
                    turn: 30 * index
                    opacity: quarter ? 1 : .6
                }
            }
            Line {
                from: 58
                to: 104
                thickness: 7
                turn: 30 * (root.now.getHours() % 12) + dial.minutes / 2
            }
            Line {
                from: 32
                to: 104
                thickness: 4
                turn: 6 * dial.minutes
            }
            Rectangle {
                anchors.centerIn: parent
                width: 11 * dial.unit
                height: width
                radius: width / 2
                color: Theme.accents.mare.dark
            }
        }
    }
    Gap {
        visible: root.shape !== "stacked"
        height: root.shape === "hands" ? 18 : root.shape === "corner" ? 12 : 14
    }
    Day {
        visible: root.shape !== "stacked"
        x: root.shape === "corner" ? 0 : (root.width - width) / 2
        size: root.shape === "hands" ? 20 : root.between(17, .02, root.shape === "corner" ? 23 : 22)
    }
}
