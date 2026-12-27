import QtQuick
import QtQuick.Templates as T

// .btn in design/orla-kit.css, with .p (primary), .d (danger) and .kn (raised, the number of a calculator).
T.Button {
    id: root

    property bool primary: false
    property bool danger: false
    property bool raised: false
    // Its text has the accent color.
    property bool tinted: false
    // Name of a symbol of IconPaths, before the text.
    property string symbol: ""
    property int symbolSize: Theme.iconSize
    // A symbol without its inside empty.
    property bool filled: false
    // The one in a row of the quick panel.
    property bool small: false
    property real textSize: small ? Theme.f1 : Theme.f2
    property real radius: Theme.buttonRadius
    property bool tabularDigits: false
    // The chosen one of a row of them has a line of the accent color: "checked".
    // Enter does what the button does. Without it, whatever is around it gets the key.
    property bool takesEnter: true

    // Its text is only its name for assistive programs: "display: T.AbstractButton.IconOnly".
    readonly property bool iconOnly: symbol !== "" && display === T.AbstractButton.IconOnly

    readonly property color base: danger ? Theme.danger : Theme.accent
    readonly property color ink: {
        if (primary) {
            return danger ? Theme.dangerInk : Theme.accentInk
        }
        return danger ? Theme.danger : tinted ? Theme.accent : Theme.ink
    }
    readonly property bool lit: enabled && (hovered || down)

    function enter(event) {
        event.accepted = takesEnter
        if (takesEnter && !event.isAutoRepeat) {
            click()
        }
    }

    // The nearest whole pixel, as browsers draw it. What comes beside it then also starts on one.
    implicitWidth: Math.round(implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(small ? Theme.smallButtonHeight : Theme.controlHeight, implicitContentHeight)
    leftPadding: small ? Theme.smallButtonPadding : Theme.buttonPadding
    rightPadding: small ? Theme.smallButtonPadding : Theme.buttonPadding
    hoverEnabled: true
    opacity: enabled ? 1 : Theme.disabledOpacity
    // The whole button fades as one picture, as in the browser.
    layer.enabled: !enabled
    scale: down ? Theme.buttonPressedScale : 1
    Accessible.name: text

    Keys.onReturnPressed: event => enter(event)
    Keys.onEnterPressed: event => enter(event)

    Behavior on scale {
        enabled: Theme.motionEnabled
        NumberAnimation { duration: Theme.pressDuration }
    }

    background: Rectangle {
        radius: root.radius
        color: {
            if (root.primary) {
                return root.lit ? (root.danger ? Theme.litDanger : Theme.litAccent) : root.base
            }
            if (root.raised) {
                return root.lit ? Theme.litSheet : Theme.raised
            }
            return !root.lit ? Theme.fill : root.danger ? Theme.dangerFill : Theme.fill2
        }

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        InnerLine {
            visible: !root.primary
            border.width: root.checked ? 2 : 1
            border.color: root.checked ? Theme.accent : root.danger && root.lit && Theme.highContrast ? Theme.danger : Theme.controlLine
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: root.radius
        }
    }
    contentItem: Item {
        id: content

        readonly property real symbolSpace: root.symbol !== "" ? root.symbolSize + Theme.buttonGap : 0

        implicitWidth: root.iconOnly ? root.symbolSize : symbolSpace + words.implicitWidth
        implicitHeight: Math.max(words.implicitHeight, root.symbol !== "" ? root.symbolSize : 0)

        Row {
            anchors.centerIn: parent
            spacing: Theme.buttonGap

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: root.symbol !== ""
                name: root.symbol
                iconColor: root.ink
                iconSize: root.symbolSize
                filled: root.filled
            }
            Label {
                id: words

                visible: !root.iconOnly
                anchors.verticalCenter: parent.verticalCenter
                // The rounding may have taken up to half a pixel, which is not a reason to cut the text.
                width: Math.min(implicitWidth, content.width - content.symbolSpace + .5)
                text: root.text
                size: root.textSize
                color: root.ink
                weight: root.raised ? 450 : 550
                tabularDigits: root.tabularDigits
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }
}
