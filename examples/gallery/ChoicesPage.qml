import QtQuick
import Orla

Page {
    id: root

    title: qsTr("Choices")
    note: qsTr("The arrows change the slider and the options")

    SettingsGroup {
        width: parent.width
        label: root.title

        SettingsRow {
            title: qsTr("Switch")
            note: qsTr("Off, on, and the same without permission to change")
            symbol: "gear"

            Row {
                spacing: 10

                Switch { text: qsTr("First example") }
                Switch { text: qsTr("Second example"); checked: true }
                Switch { text: qsTr("Third example"); enabled: false }
                Switch { text: qsTr("Fourth example"); checked: true; enabled: false }
            }
        }
        SettingsRow {
            title: qsTr("Slider")
            note: qsTr("In steps of 5")

            Slider { width: 246; label: qsTr("Slider"); to: 100; value: 40; stepSize: 5 }
        }
        SettingsRow {
            title: qsTr("Slider, off")

            Slider { width: 246; label: qsTr("Slider, off"); to: 100; value: 40; enabled: false }
        }
        SettingsRow {
            title: qsTr("Options")

            SegmentedControl { label: qsTr("Options"); options: [qsTr("Day"), qsTr("Week"), qsTr("Month")]; currentIndex: 1 }
        }
        SettingsRow {
            title: qsTr("Options, off")

            SegmentedControl { label: qsTr("Options, off"); options: [qsTr("Day"), qsTr("Week"), qsTr("Month")]; enabled: false }
        }
    }
}
