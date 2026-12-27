import QtQuick
import QtQuick.Templates as T
import Orla

// .isl button of design/orla-kit.css. "text" is always its name; the content is what is drawn.
T.AbstractButton {
    id: root

    // Its menu or panel is open.
    property bool opened: false
    property int weight: 400
    // Beside the text, or in its place.
    property string symbol: ""
    property bool showsText: true
    // The widest that the text may be.
    property real mostText: Infinity
    readonly property bool lit: hovered || down || opened

    implicitHeight: Theme.islandButtonHeight
    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    leftPadding: Theme.islandButtonPadding
    rightPadding: Theme.islandButtonPadding
    hoverEnabled: true
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.buttonRadius
        color: root.lit ? Theme.fill2 : Qt.alpha(Theme.fill2, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            inset: true
            controlRadius: Theme.buttonRadius
        }
    }
    contentItem: Item {
        implicitWidth: row.implicitWidth

        Row {
            id: row

            anchors.verticalCenter: parent.verticalCenter
            spacing: Theme.islandButtonGap

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: root.symbol !== ""
                name: root.symbol
                iconSize: Theme.iconSize
                iconColor: Theme.ink
            }
            Label {
                visible: root.showsText
                width: Math.min(implicitWidth, root.mostText)
                elide: Text.ElideRight
                text: root.text
                weight: root.weight
                Accessible.ignored: true
            }
        }
    }
}
