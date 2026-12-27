pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Settings

Page {
    id: root

    // In the order of the prototype. The keys of an object come sorted.
    readonly property var accentNames: ["mare", "coral", "sol", "mata", "ceu", "ameixa"]

    title: qsTr("Appearance")
    note: qsTr("These preferences are stored, and reach every open window of Orla")

    component Percentage: Row {
        property alias slider: slider
        property alias value: slider.value

        spacing: 12

        Slider {
            id: slider
            width: 190
        }
        Label {
            width: 44
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("%1%").arg(slider.value)
            size: Theme.f1
            color: Theme.ink2
            tabularDigits: true
            horizontalAlignment: Text.AlignRight
        }
    }

    SettingsGroup {
        width: parent.width
        label: root.title

        SettingsRow {
            title: qsTr("Theme")

            SegmentedControl {
                id: themeChoice
                label: qsTr("Theme")
                options: [qsTr("Light"), qsTr("Dark")]
                onActivated: index => Appearance.dark = index === 1

                // Unlike a plain binding, it goes on after a choice changes the property.
                Binding { target: themeChoice; property: "currentIndex"; value: Appearance.dark ? 1 : 0 }
            }
        }
        SettingsRow {
            title: qsTr("Accent color")

            SegmentedControl {
                id: accentChoice
                label: qsTr("Accent color")
                options: root.accentNames.map(name => Theme.accents[name].name)
                onActivated: index => Appearance.accent = root.accentNames[index]

                Binding { target: accentChoice; property: "currentIndex"; value: root.accentNames.indexOf(Appearance.accent) }
            }
        }
        SettingsRow {
            title: qsTr("Text size")
            note: qsTr("Used in all applications")

            Percentage {
                value: Appearance.textScale
                slider { label: qsTr("Text size"); from: 85; to: 135; stepSize: 5; onMoved: Appearance.textScale = slider.value }
            }
        }
        SettingsRow {
            title: qsTr("Transparency")
            note: qsTr("Without effect until the glass is connected to the compositor")

            Percentage {
                value: Appearance.glass
                slider { label: qsTr("Transparency"); to: 100; stepSize: 1; onMoved: Appearance.glass = slider.value }
            }
        }
        SettingsRow {
            title: qsTr("Animations")

            Switch {
                text: qsTr("Animations")
                checked: Appearance.motion
                onToggled: Appearance.motion = checked
            }
        }
    }
    Heading { text: qsTr("Accessibility") }
    SettingsGroup {
        width: parent.width
        label: qsTr("Accessibility")

        SettingsRow {
            title: qsTr("High contrast")
            note: qsTr("Stronger lines and texts, without transparency")

            Switch {
                text: qsTr("High contrast")
                checked: Appearance.highContrast
                onToggled: Appearance.highContrast = checked
            }
        }
        SettingsRow {
            title: qsTr("Highlight what has the focus")
            note: qsTr("A strong outline when using the keyboard or clicking")

            Switch {
                text: qsTr("Highlight what has the focus")
                checked: Appearance.strongFocus
                onToggled: Appearance.strongFocus = checked
            }
        }
    }
}
