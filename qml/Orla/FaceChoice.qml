import QtQuick
import QtQuick.Templates as T

// One of the pictures that an account can have, in design/Ajustes.dc.html. Its text is only the name for assistive
// programs, always needed.
T.AbstractButton {
    id: root

    required property string name // Of the person.
    property string symbol: ""
    property url picture: ""
    property string accent: "mare"
    property real letterSize: Theme.smallFaceLetter
    // Behind the ring of the chosen one.
    property color ground: Theme.sheet

    implicitWidth: Theme.smallFaceSize
    implicitHeight: Theme.smallFaceSize
    focusPolicy: Qt.StrongFocus
    hoverEnabled: true
    Accessible.role: Accessible.RadioButton
    Accessible.name: text
    Accessible.checkable: true
    // The button writes over it when an assistive program starts.
    Accessible.onCheckableChanged: Accessible.checkable = true
    Accessible.checked: checked
    Accessible.onPressAction: click()
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    contentItem: AccountFace {
        name: root.name
        symbol: root.symbol
        picture: root.picture
        accent: root.accent
        letterSize: root.letterSize
    }
    background: Item {
        // "0 0 0 2px var(--sheet), 0 0 0 4px var(--accent)".
        Rectangle {
            anchors.fill: parent
            anchors.margins: -Theme.swatchRingGap - Theme.swatchRingWidth
            visible: root.checked
            radius: height / 2
            color: root.ground
            border.width: Theme.swatchRingWidth
            border.color: Theme.accent
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: height / 2
            anchors.margins: -margin - (root.checked ? Theme.swatchRingGap + Theme.swatchRingWidth : 0)
        }
    }
}
