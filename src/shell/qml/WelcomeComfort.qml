import QtQuick
import Orla
import Orla.Settings
import Orla.Shell

// What makes Orla easier to see and to use.
WelcomePage {
    id: root

    readonly property var sizes: [90, 100, 115, 130]

    title: qsTr("Is it easy to see?")
    note: qsTr("Adjust it until it is comfortable. This page already shows how it looks.")

    component Choice: SettingsRow {
        id: row

        required property bool on

        signal turned(on: bool)

        Switch {
            text: row.title
            checked: row.on
            onToggled: {
                row.turned(checked)
                checked = Qt.binding(() => row.on)
            }
        }
    }

    SettingsGroup {
        width: parent.width

        SettingsRow {
            id: size

            title: qsTr("Text size")
            note: qsTr("For every application of Orla")

            SegmentedControl {
                label: size.title
                options: [qsTr("Small"), qsTr("Normal"), qsTr("Large"), qsTr("Larger")]
                maximumWidth: size.controlRoom
                // The nearest one, when the person chose another in the settings.
                currentIndex: root.sizes.reduce((best, one, index) =>
                    Math.abs(one - Appearance.textScale) < Math.abs(root.sizes[best] - Appearance.textScale) ? index : best, 0)
                onActivated: index => Appearance.textScale = root.sizes[index]
            }
        }
        Choice {
            title: qsTr("High contrast")
            note: qsTr("Stronger lines and texts, without transparency")
            on: Appearance.highContrast
            onTurned: on => Appearance.highContrast = on
        }
        Choice {
            title: qsTr("Large pointer")
            on: Appearance.bigPointer
            onTurned: on => Appearance.bigPointer = on
        }
        Choice {
            title: qsTr("Highlight what has the focus")
            note: qsTr("A strong outline when navigating with the keyboard or clicking")
            on: Appearance.strongFocus
            onTurned: on => Appearance.strongFocus = on
        }
        Choice {
            title: qsTr("Animations")
            note: qsTr("Transitions of windows, menus and panels")
            on: Appearance.motion
            onTurned: on => Appearance.motion = on
        }
    }
}
