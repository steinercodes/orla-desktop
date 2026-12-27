import QtQuick
import QtQuick.Templates as T

// .ib in design/orla-kit.css. The text is not shown: it is the name for assistive programs, and always needed.
T.AbstractButton {
    id: root

    property string symbol: ""
    property int symbolSize: Theme.iconSize
    // A symbol without its inside empty.
    property bool filled: false
    // As dark as a text, where it is not beside one.
    property bool strong: false
    // What it does takes something away.
    property bool danger: false
    // Another color for the symbol, unless it is transparent.
    property color tint: "transparent"
    // On a ground that is dark in both themes: .full of design/Galeria.dc.html.
    property bool overDark: false
    // While what it began goes on: [data-spin=true].
    property bool busy: false
    readonly property bool lit: enabled && (hovered || down)
    readonly property color chosen: overDark ? Theme.stageAccent : Theme.accent
    readonly property color ink: overDark ? Theme.stageInk : Theme.ink
    readonly property color ink2: overDark ? Theme.stageInk2 : Theme.ink2
    readonly property color ground: overDark ? Theme.stageFill2 : Theme.fill2

    implicitWidth: Theme.iconButtonSize
    implicitHeight: Theme.iconButtonSize
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.iconButtonDisabledOpacity
    layer.enabled: !enabled
    scale: down ? Theme.iconButtonPressedScale : 1
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    Behavior on scale {
        enabled: Theme.motionEnabled
        NumberAnimation { duration: Theme.pressDuration }
    }

    background: Rectangle {
        radius: Theme.iconButtonRadius
        color: root.checked ? Qt.alpha(root.chosen, Theme.selection.a) : root.lit ? root.ground : Qt.alpha(root.ground, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.iconButtonRadius
            line: root.chosen
        }
    }
    contentItem: Item {
        Icon {
            id: picture

            anchors.centerIn: parent
            name: root.symbol
            iconSize: root.symbolSize
            filled: root.filled
            iconColor: root.tint.a > 0 ? root.tint : root.danger ? Theme.danger : root.checked ? root.chosen : root.lit || root.strong ? root.ink : root.ink2

            RotationAnimator on rotation {
                running: root.busy && root.visible && Theme.motionEnabled
                from: 0
                to: 360
                duration: Theme.symbolSpinDuration
                loops: Animation.Infinite
                onStopped: picture.rotation = 0
            }
        }
    }
}
