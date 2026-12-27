import QtQuick
import Orla
import Orla.App

// The window of the application: design/Calculadora.dc.html.
AppWindow {
    id: root

    readonly property alias calculator: machine
    readonly property real side: Theme.calcPadding - Theme.frameSide
    // The display and what is under it share the room, as the flexible boxes of the design.
    readonly property real room: end - Theme.contentLine - modes.height - Theme.calcGap - (functions.visible ? functions.height + Theme.calcGap : 0) - Theme.calcGap
    readonly property real spare: room - Theme.calcShownBasis - Theme.calcKeysBasis
    readonly property real shownShare: {
        const inner = Theme.calcShownBasis - 2 * Theme.calcShownPadding
        const other = Theme.calcKeysBasis - (past.visible ? 2 * Theme.calcHistoryPadding : 0)
        return spare >= 0 ? .5 : inner / (inner + other)
    }

    readonly property real end: panel.height - (Theme.calcPadding - Theme.frameSide)
    // Under the display.
    readonly property real middle: shown.y + shown.height + Theme.calcGap

    function copy() {
        if (machine.copy()) {
            message.say(qsTr("Result copied"))
        }
    }
    function paste() {
        if (!machine.paste()) {
            message.say(qsTr("What was copied is not a calculation"))
        }
    }
    function press(event) {
        switch (event.key) {
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (!event.isAutoRepeat) {
                machine.press(Calculator.Equals)
            }
            return true
        case Qt.Key_Backspace:
            machine.press(Calculator.Erase)
            return true
        case Qt.Key_Escape:
        case Qt.Key_Delete:
            machine.press(Calculator.Clear)
            return true
        }
        return machine.type(event.text)
    }

    title: qsTr("Calculator")
    // Of dados/aplicativos.json.
    preferredSize: Qt.size(340, 540)
    minimumWidth: 300 - 2 * Theme.frameSide
    minimumHeight: 460 - Theme.frameTop - Theme.frameSide

    Calculator {
        id: machine

        onAnswered: shown.Accessible.announce(result, Accessible.Polite)
    }
    FocusScope {
        id: panel

        anchors.fill: parent
        focus: true
        Keys.onPressed: event => {
            if (event.matches(StandardKey.Copy)) {
                root.copy()
            } else if (event.matches(StandardKey.Paste)) {
                root.paste()
            } else if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier) || !root.press(event)) {
                event.accepted = false
            }
        }

        // It has the keyboard while no control has it.
        Item {
            id: rest

            focus: true
        }
        SegmentedControl {
            id: modes

            x: root.side
            y: Theme.contentLine
            options: [qsTr("Standard"), qsTr("Scientific")]
            currentIndex: CalculatorPreferences.scientific ? 1 : 0
            label: qsTr("Mode")
            onActivated: index => CalculatorPreferences.scientific = index === 1
        }
        IconButton {
            id: historyButton

            x: root.width - root.side - width
            y: modes.y + Math.round((modes.height - height) / 2)
            focusPolicy: Qt.TabFocus
            checkable: true
            symbol: "history"
            text: qsTr("History")
            onClicked: {
                if (checked && visualFocus) {
                    past.takeKeyboard()
                }
            }
        }
        Shown {
            id: shown

            x: root.side
            y: modes.y + modes.height + Theme.calcGap
            width: root.width - 2 * x
            height: Math.max(Theme.calcShownLeast, Theme.calcShownBasis + root.spare * root.shownShare)
            written: machine.expression
            result: machine.result
            onClicked: root.copy()
        }
        HistorySheet {
            id: past

            visible: historyButton.checked
            x: root.side
            y: Math.round(root.middle)
            width: shown.width
            height: root.end - y
            calculator: machine
            onChosen: row => {
                machine.recall(row)
                historyButton.checked = false
                rest.forceActiveFocus(Qt.OtherFocusReason)
            }
        }
        FunctionKeys {
            id: functions

            visible: CalculatorPreferences.scientific && !historyButton.checked
            x: root.side
            y: Math.round(root.middle)
            width: shown.width
            onPressed: key => machine.press(key)
        }
        NumberKeys {
            readonly property real start: root.middle + (functions.visible ? functions.height + Theme.calcGap : 0)

            visible: !historyButton.checked
            x: root.side
            y: Math.round(start)
            offset: start - y
            width: shown.width
            height: root.end - y
            comma: machine.comma
            onPressed: key => machine.press(key)
        }
    }
    AppMessage { id: message }
}
