pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// The page of the sound in the quick panel.
QuickPage {
    id: root

    title: qsTr("Sound")
    foot: qsTr("Sound settings")

    QuickSection {
        title: qsTr("Output")
        visible: Sound.available && outputs.count > 0

        Repeater {
            id: outputs

            model: Sound.outputs

            QuickRow {
                required property soundDevice entry

                width: parent.width
                text: entry.name
                note: SoundNames.place(entry.kind)
                symbol: SoundNames.output(entry.kind)
                on: entry.inUse
                isExclusive: true
                onClicked: {
                    Sound.useOutput(entry.id)
                    Sound.play("volume")
                }
            }
        }
        QuickRow {
            width: parent.width
            text: qsTr("Volume above 100%")
            note: qsTr("Up to 150%. The sound may distort")
            symbol: "plus"
            on: Sound.amplified
            toggles: true
            onClicked: Sound.amplified = !Sound.amplified
        }
    }
    QuickSection {
        title: qsTr("Volume of each application")
        visible: Sound.available

        Repeater {
            model: Sound.programs

            QuickRow {
                required property soundProgram entry

                width: parent.width
                text: entry.name
                symbol: "music"
                acts: false
                hasLevel: true
                level: entry.muted ? 0 : entry.volume
                onLevelChosen: percent => Sound.setProgramVolume(entry.id, percent)
            }
        }
        QuickRow {
            width: parent.width
            text: qsTr("Notices and system")
            symbol: "bell"
            acts: false
            hasLevel: true
            level: Sound.effectsVolume
            onLevelChosen: percent => {
                later.percent = percent
                later.start()
            }
            onLevelLeft: {
                if (later.running) {
                    later.stop()
                    Sound.effectsVolume = later.percent
                }
                Sound.play("notice")
            }

            // It is a preference: each one goes to the disk, and to every program.
            Timer {
                id: later

                property int percent: 0

                interval: 60
                onTriggered: Sound.effectsVolume = percent
            }
        }
    }
    QuickSection {
        title: qsTr("Microphone")
        visible: Sound.available && Sound.input.id !== ""

        QuickRow {
            width: parent.width
            text: Sound.input.name
            note: Sound.inputMuted ? qsTr("Off") : qsTr("On")
            symbol: Sound.inputMuted ? "micOff" : SoundNames.input(Sound.input.kind)
            on: !Sound.inputMuted
            toggles: true
            hasLevel: true
            level: Sound.inputMuted ? 0 : Sound.inputVolume
            onClicked: Sound.inputMuted = !Sound.inputMuted
            onLevelChosen: percent => Sound.inputVolume = percent
        }
    }
    Label {
        visible: !Sound.available
        x: Theme.quickNotePadding
        width: parent.width - 2 * x
        text: qsTr("The sound service is not answering.")
        color: Theme.ink2
        wrapMode: Text.Wrap
    }
}
