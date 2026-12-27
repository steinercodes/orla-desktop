pragma ComponentBehavior: Bound
import QtQuick
import Orla

// The three rows of the scientific mode, over the usual keys.
Item {
    id: root

    readonly property int columns: 5
    readonly property var keys: [
        { sign: qsTranslate("Calculator", "sin"), key: Calculator.Sine, name: qsTr("Sine") },
        { sign: qsTranslate("Calculator", "cos"), key: Calculator.Cosine, name: qsTr("Cosine") },
        { sign: qsTranslate("Calculator", "tan"), key: Calculator.Tangent, name: qsTr("Tangent") },
        { sign: "√", key: Calculator.Root, name: qsTr("Square root") },
        { sign: "xʸ", key: Calculator.Power, name: qsTr("Power") },
        { sign: qsTranslate("Calculator", "log"), key: Calculator.Logarithm, name: qsTr("Logarithm") },
        { sign: qsTranslate("Calculator", "ln"), key: Calculator.NaturalLogarithm, name: qsTr("Natural logarithm") },
        { sign: "π", key: Calculator.Pi, name: qsTr("Pi") },
        { sign: "e", key: Calculator.Euler, name: qsTr("Euler's number") },
        { sign: "n!", key: Calculator.Factorial, name: qsTr("Factorial") },
        { sign: "x²", key: Calculator.Square, name: qsTr("Square") },
        { sign: "(", key: Calculator.Open, name: qsTr("Open parenthesis") },
        { sign: ")", key: Calculator.Close, name: qsTr("Close parenthesis") },
        { sign: "1/x", key: Calculator.Inverse, name: qsTr("One over it") },
        // The letter that keyboards have for it is not in every font.
        { sign: "", symbol: "back", key: Calculator.Erase, name: qsTr("Erase") }
    ]

    signal pressed(key: int)

    implicitHeight: Math.ceil(keys.length / columns) * (Theme.calcFunctionHeight + Theme.calcFunctionGap) - Theme.calcFunctionGap
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Functions")

    Repeater {
        model: root.keys

        CalculatorKey {
            required property var modelData
            required property int index
            readonly property real step: (root.width + Theme.calcFunctionGap) / root.columns

            x: Math.round(index % root.columns * step)
            y: Math.floor(index / root.columns) * (Theme.calcFunctionHeight + Theme.calcFunctionGap)
            width: Math.round((index % root.columns + 1) * step - Theme.calcFunctionGap) - x
            height: Theme.calcFunctionHeight
            key: modelData.key
            text: modelData.sign
            description: modelData.name
            symbol: modelData.symbol ?? ""
            symbolSize: Theme.smallIconSize
            textSize: Theme.f1
            onClicked: root.pressed(key)
        }
    }
}
