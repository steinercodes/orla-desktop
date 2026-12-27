pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T

// .keyb in design/orla-kit.css: the keys of a shortcut, and where new ones are recorded. Its text is the name for
// assistive programs, always needed.
T.AbstractButton {
    id: root

    property list<string> keys: []
    // What takes the place of the keys: that it waits for them, or that there are none.
    property string message: ""
    property bool recording: false
    readonly property bool lit: enabled && (hovered || down)

    implicitWidth: Math.round(contentItem.implicitWidth
        + 2 * (recording ? Theme.recordingPadding : Theme.keyButtonPadding))
    implicitHeight: Theme.keyButtonHeight
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity
    layer.enabled: !enabled
    Accessible.name: text
    Accessible.description: message !== "" ? message : keys.join("+")
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.keyButtonRadius
        color: root.recording ? Theme.raised : root.lit ? Theme.fill2 : Qt.alpha(Theme.fill2, 0)

        Rectangle {
            anchors.fill: parent
            anchors.margins: -Theme.recordingWidth
            visible: root.recording
            radius: parent.radius + Theme.recordingWidth
            color: "transparent"
            border.width: Theme.recordingWidth
            border.color: Theme.accent
        }
        FocusRing {
            byKeyboard: root.visualFocus && !root.recording
            focused: root.activeFocus && !root.recording
            controlRadius: Theme.keyButtonRadius
        }
    }
    contentItem: Item {
        implicitWidth: root.message !== "" ? words.implicitWidth : caps.implicitWidth

        Row {
            id: caps

            anchors.centerIn: parent
            visible: root.message === ""
            spacing: Theme.keyButtonSpacing

            Repeater {
                model: root.message === "" ? root.keys : []

                KeyCap {
                    required property string modelData

                    text: modelData
                }
            }
        }
        Label {
            id: words

            anchors.centerIn: parent
            visible: text !== ""
            text: root.message
            weight: root.recording ? 600 : 400
            color: root.recording ? Theme.accent : Theme.ink3
            Accessible.ignored: true
        }
    }
}
