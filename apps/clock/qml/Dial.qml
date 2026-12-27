pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Orla

// A clock with hands, as the first page of design/Relogio.dc.html draws it on 200 × 200.
Item {
    id: root

    // Since midnight.
    property real second: 0
    readonly property real unit: width / 200

    function ticks(isHour) {
        let path = ""
        for (let i = 0; i < 60; ++i) {
            if ((i % 5 === 0) === isHour) {
                const angle = i * Math.PI / 30
                const at = far => `${(100 + Math.sin(angle) * far) * unit} ${(100 - Math.cos(angle) * far) * unit}`
                path += `M${at(isHour ? 78 : 84)}L${at(87)}`
            }
        }
        return path
    }

    component Ticks: ShapePath {
        id: marks

        property alias path: written.path

        fillColor: "transparent"
        capStyle: ShapePath.RoundCap

        PathSvg { id: written }
    }
    // From "start" to "end", as far as the center is 100.
    component Hand: Rectangle {
        id: hand

        property real turn: 0
        property real start: 100
        required property real end
        required property real thickness

        x: (100 - hand.thickness / 2) * root.unit
        y: (hand.end - hand.thickness / 2) * root.unit
        width: hand.thickness * root.unit
        height: (hand.start - hand.end + hand.thickness) * root.unit
        radius: width / 2
        antialiasing: true
        transform: Rotation {
            origin.x: hand.width / 2
            origin.y: 100 * root.unit - hand.y
            angle: hand.turn
        }
    }

    implicitWidth: Theme.clockDialSize
    implicitHeight: Theme.clockDialSize
    Accessible.role: Accessible.Graphic

    Rectangle {
        anchors.centerIn: parent
        width: 193 * root.unit
        height: width
        radius: width / 2
        color: Theme.sunk
        border.width: root.unit
        border.color: Theme.controlLine
    }
    Shape {
        anchors.fill: parent
        preferredRendererType: Theme.shapeRenderer

        Ticks {
            path: root.ticks(false)
            strokeColor: Theme.line2
            strokeWidth: 1.4 * root.unit
        }
        Ticks {
            path: root.ticks(true)
            strokeColor: Theme.ink2
            strokeWidth: 3 * root.unit
        }
    }
    Hand {
        end: 56
        thickness: 7
        turn: root.second / 120 % 360
        color: Theme.ink
    }
    Hand {
        end: 32
        thickness: 4.5
        turn: root.second / 10 % 360
        color: Theme.ink
    }
    Hand {
        start: 116
        end: 26
        thickness: 2
        turn: root.second * 6 % 360
        color: Theme.accent
    }
    Rectangle {
        anchors.centerIn: parent
        width: 10 * root.unit
        height: width
        radius: width / 2
        color: Theme.accent
    }
}
