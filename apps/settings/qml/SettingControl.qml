pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App

// One control of a row, from its description in Section.qml.
Item {
    id: root

    required property var spec
    // The title of the row, for assistive programs.
    required property string title
    // The most that it can take.
    required property real room
    required property AppMenu menu
    // Of the tallest one of the row: all of them have the same middle.
    property real lineHeight: 0

    readonly property real ownHeight: control.height
    readonly property string kind: spec?.kind ?? ""
    readonly property var value: spec?.value
    // The same text while the options are the same, so that nothing is drawn again when only the value changes.
    readonly property string names: JSON.stringify((spec?.options ?? []).map(option => option[1]))

    // What the person began to change or to press. The rows may move in the meantime, as when a program stops playing, and
    // then this one is already about something else.
    property var held: null

    // The control goes back to what is stored, also when the change was refused.
    function set(value) {
        (held ?? spec).set(value)
    }
    function hold(pressed) {
        if (pressed) {
            held = spec
        } else {
            // After what comes with it.
            Qt.callLater(() => held = null)
        }
    }

    width: control.width
    height: Math.max(lineHeight, ownHeight)
    enabled: !(spec?.disabled ?? false)

    Loader {
        id: control

        anchors.verticalCenter: parent.verticalCenter
        sourceComponent: {
            switch (root.kind) {
            case "switch": return switchControl
            case "range": return rangeControl
            case "choice": return choiceControl
            case "list": return listControl
            case "text": return textControl
            case "fact": return factControl
            case "used": return usedControl
            case "busy": return busyControl
            case "bands": return bandsControl
            case "button": return buttonControl
            case "action": return actionControl
            case "keys": return keysControl
            case "colors": return colorsControl
            default: return null
            }
        }
    }

    Component {
        id: switchControl

        Switch {
            id: toggle

            text: root.title
            checked: root.value ?? false
            onToggled: {
                root.set(checked)
                checked = Qt.binding(() => root.value ?? false)
            }
        }
    }
    Component {
        id: rangeControl

        Item {
            implicitWidth: Math.min(Theme.rangeWidth, root.room)
            implicitHeight: slider.implicitHeight

            Slider {
                id: slider

                function store() {
                    later.stop()
                    root.set(value)
                    value = Qt.binding(() => root.value ?? 0);
                    (root.held ?? root.spec).done?.()
                }

                width: parent.width - Theme.rangeGap - Theme.rangeValueWidth
                label: root.title
                from: root.spec?.from ?? 0
                to: root.spec?.to ?? 1
                stepSize: root.spec?.step ?? 1
                snapMode: Slider.SnapAlways
                value: root.value ?? 0
                onMoved: {
                    if (!pressed) {
                        store()
                    } else if (!later.running) {
                        later.start()
                    }
                }
                onPressedChanged: {
                    if (!pressed) {
                        store()
                    }
                    root.hold(pressed)
                }
                Accessible.description: amount.text

                // Every program follows each change, so there are not more of them than a person sees.
                Timer {
                    id: later

                    interval: 60
                    onTriggered: root.set(slider.value)
                }
            }
            Label {
                id: amount

                x: parent.width - width
                anchors.verticalCenter: parent.verticalCenter
                width: Theme.rangeValueWidth
                horizontalAlignment: Text.AlignRight
                text: Math.round(slider.value) + (root.spec?.unit ?? "")
                size: Theme.f1
                tabularDigits: true
                color: Theme.ink2
                Accessible.ignored: true
            }
        }
    }
    Component {
        id: choiceControl

        SegmentedControl {
            readonly property int chosen: (root.spec?.options ?? []).findIndex(option => option[0] === root.value)

            label: root.title
            maximumWidth: root.room
            options: JSON.parse(root.names)
            currentIndex: chosen
            onActivated: index => {
                root.set(root.spec.options[index][0])
                currentIndex = Qt.binding(() => chosen)
            }
        }
    }
    Component {
        id: listControl

        SelectButton {
            label: root.title
            text: root.spec?.options?.find(option => option[0] === root.value)?.[1] ?? root.spec?.otherwise ?? ""
            open: root.menu.visible && root.menu.opener === this
            onAsked: root.menu.openUnder(this, root.spec.options.map(([value, name]) => ({
                label: name, checked: value === root.value, run: () => root.set(value) })))
        }
    }
    Component {
        id: textControl

        TextField {
            function store() {
                const wanted = text.trim()
                if (wanted !== "" && wanted !== root.value) {
                    root.set(wanted)
                }
                text = Qt.binding(() => root.value ?? "")
            }

            implicitWidth: Math.min(root.spec?.width ?? 190, root.room)
            label: root.title
            text: root.value ?? ""
            maximumLength: root.spec?.length ?? 24
            onAccepted: store()
            onActiveFocusChanged: {
                if (!activeFocus) {
                    store()
                }
            }
            Keys.onEscapePressed: text = Qt.binding(() => root.value ?? "")
        }
    }
    Component {
        id: factControl

        Label {
            width: Math.min(implicitWidth, root.room)
            horizontalAlignment: Text.AlignRight
            text: root.value ?? ""
            tabularDigits: true
            color: Theme.ink2
            wrapMode: Text.Wrap
        }
    }
    Component {
        id: usedControl

        Row {
            spacing: Theme.usedMarkGap

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: "check"
                iconSize: Theme.smallIconSize
                iconColor: Theme.accent
            }
            Label {
                text: root.value ?? ""
                weight: 600
                color: Theme.accent
            }
        }
    }
    Component {
        id: busyControl

        Spinner {}
    }
    Component {
        id: bandsControl

        EqualizerBands {
            width: root.room
            gains: root.value ?? [0, 0, 0, 0, 0]
            onChanged: gains => root.set(gains)
        }
    }
    Component {
        id: buttonControl

        Button {
            text: root.value ?? ""
            symbol: root.spec?.symbol ?? ""
            primary: root.spec?.primary ?? false
            danger: root.spec?.danger ?? false
            Accessible.description: root.title
            onPressedChanged: root.hold(pressed)
            onClicked: (root.held ?? root.spec).run(root.Window.window)
        }
    }
    Component {
        id: actionControl

        IconButton {
            text: root.value ?? ""
            symbol: root.spec?.symbol ?? ""
            onPressedChanged: root.hold(pressed)
            onClicked: (root.held ?? root.spec).run(root.Window.window)
        }
    }
    Component {
        id: keysControl

        ShortcutButton {
            title: root.title
            shortcut: root.value ?? ""
        }
    }
    Component {
        id: colorsControl

        AccentChoice {
            maximumWidth: root.room
        }
    }
}
