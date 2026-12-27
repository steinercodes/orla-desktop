pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services
import Orla.Shell

// The short sounds of the desktop. They can also be heard here while they are off.
WelcomePage {
    id: root

    readonly property var timbres: [["water", qsTr("Water")], ["wood", qsTr("Wood")], ["crystal", qsTr("Crystal")]]

    title: qsTr("Do you want to hear Orla?")
    note: qsTr("Short sounds tell what happens. Listen to them, and choose.")

    SettingsGroup {
        width: parent.width

        WelcomeChoice {
            title: qsTr("Play sounds")
            note: SoundNames.silence || qsTr("Later, each one can be turned off in the settings")
            on: Sound.effects
            onTurned: on => Sound.effects = on
        }
        SettingsRow {
            id: timbre

            title: qsTr("Timbre")

            SegmentedControl {
                label: timbre.title
                options: root.timbres.map(one => one[1])
                maximumWidth: timbre.controlRoom
                currentIndex: root.timbres.findIndex(one => one[0] === Sound.timbre)
                onActivated: index => {
                    Sound.timbre = root.timbres[index][0]
                    Sound.listen(["notice"])
                }
            }
        }
    }
    Flow {
        width: parent.width
        spacing: Theme.buttonGap
        Accessible.role: Accessible.Grouping
        Accessible.name: qsTr("Listen")

        Repeater {
            model: SoundNames.moments

            Button {
                required property var modelData

                text: modelData.title
                symbol: "play"
                enabled: SoundNames.silence === ""
                onClicked: Sound.listen(modelData.effects)
            }
        }
    }
}
