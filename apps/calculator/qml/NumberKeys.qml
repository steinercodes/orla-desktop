pragma ComponentBehavior: Bound
import QtQuick
import Orla

// The keys that are always there. They take all the room that they get.
Item {
    id: root

    required property string comma
    // The part of a pixel that was rounded off where this starts.
    property real offset: 0
    readonly property int columns: 4
    readonly property var keys: [
        { sign: "C", key: Calculator.Clear, name: qsTr("Clear") },
        { sign: "( )", key: Calculator.Parenthesis, name: qsTr("Parentheses") },
        { sign: "%", key: Calculator.Percent, name: qsTr("Percent") },
        { sign: "÷", key: Calculator.Divide, name: qsTr("Divide") },
        { sign: "7", key: Calculator.Seven, raised: true },
        { sign: "8", key: Calculator.Eight, raised: true },
        { sign: "9", key: Calculator.Nine, raised: true },
        { sign: "×", key: Calculator.Multiply, name: qsTr("Multiply") },
        { sign: "4", key: Calculator.Four, raised: true },
        { sign: "5", key: Calculator.Five, raised: true },
        { sign: "6", key: Calculator.Six, raised: true },
        { sign: "−", key: Calculator.Subtract, name: qsTr("Subtract") },
        { sign: "1", key: Calculator.One, raised: true },
        { sign: "2", key: Calculator.Two, raised: true },
        { sign: "3", key: Calculator.Three, raised: true },
        { sign: "+", key: Calculator.Add, name: qsTr("Add") },
        { sign: "±", key: Calculator.Sign, raised: true, name: qsTr("Change the sign") },
        { sign: "0", key: Calculator.Zero, raised: true },
        { sign: comma, key: Calculator.Comma, raised: true, name: comma === "," ? qsTr("Comma") : qsTr("Point") },
        { sign: "=", key: Calculator.Equals, name: qsTr("Equals") }
    ]
    readonly property int rows: keys.length / columns

    signal pressed(key: int)

    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Numbers and operations")

    Repeater {
        model: root.keys

        CalculatorKey {
            required property var modelData
            required property int index
            readonly property int column: index % root.columns
            readonly property int row: Math.floor(index / root.columns)
            readonly property real stepX: (root.width + Theme.calcKeyGap) / root.columns
            readonly property real stepY: (root.height - root.offset + Theme.calcKeyGap) / root.rows

            x: Math.round(column * stepX)
            y: Math.round(root.offset + row * stepY)
            width: Math.round((column + 1) * stepX - Theme.calcKeyGap) - x
            height: Math.round(root.offset + (row + 1) * stepY - Theme.calcKeyGap) - y
            key: modelData.key
            text: modelData.sign
            description: modelData.name ?? modelData.sign
            raised: modelData.raised ?? false
            primary: key === Calculator.Equals
            tinted: !raised && !primary
            radius: Math.min(Theme.calcKeyRadius, height / 2)
            // Large letters in the smallest window would not fit.
            textSize: Math.min(Theme.f4, height * .9)
            onClicked: root.pressed(key)
        }
    }
}
