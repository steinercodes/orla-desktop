import QtQuick
import QtQuick.Templates as T

// .selb in design/orla-kit.css: shows the current option, and opens the list of them.
T.AbstractButton {
    id: root

    // The name for assistive programs, always needed. The text is the current option.
    property string label: ""
    // Its list is open.
    property bool open: false
    readonly property bool lit: enabled && (hovered || down || open)

    signal asked()

    implicitWidth: Math.min(Theme.selectMaximumWidth,
        Math.round(Theme.selectPadding + words.implicitWidth + Theme.buttonGap + Theme.smallIconSize + Theme.selectEndPadding))
    implicitHeight: Theme.controlHeight
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity
    layer.enabled: !enabled
    Accessible.role: Accessible.ComboBox
    Accessible.name: label
    Accessible.description: text
    Accessible.onPressAction: click()
    onClicked: asked()
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onUpPressed: asked()
    Keys.onDownPressed: asked()

    background: Rectangle {
        radius: Theme.buttonRadius
        color: root.lit ? Theme.sheet : Theme.raised

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        LayeredShadow {
            z: -1
            visible: !root.lit
            radius: Theme.buttonRadius
            layers: Theme.shadow1
        }
        Rectangle {
            z: -1
            anchors.fill: parent
            anchors.margins: -1
            radius: Theme.buttonRadius + 1
            color: "transparent"
            border.width: 1
            border.color: root.lit ? Theme.line2 : Theme.controlLine
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.buttonRadius
        }
    }
    contentItem: Item {
        Label {
            id: words

            x: Theme.selectPadding
            width: root.width - x - Theme.buttonGap - Theme.smallIconSize - Theme.selectEndPadding + .5
            height: parent.height
            text: root.text
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Icon {
            x: root.width - Theme.selectEndPadding - width
            anchors.verticalCenter: parent.verticalCenter
            name: "down"
            iconSize: Theme.smallIconSize
            iconColor: Theme.ink
        }
    }
}
