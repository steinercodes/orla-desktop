import QtQuick
import Orla
import Orla.Services

// The output in use, its volume, and what comes out of it now.
Rectangle {
    id: root

    implicitHeight: meter.y + meter.height + Theme.soundHeadBottom
    radius: Theme.groupRadius
    color: Theme.fill
    enabled: Sound.output.id !== ""

    // Only while a person can see it.
    Binding {
        target: Sound
        property: "metering"
        value: root.visible && root.enabled && root.Window.visibility !== Window.Hidden && root.Window.visibility !== Window.Minimized
    }
    IconButton {
        id: mute

        x: Theme.soundHeadPadding
        y: controls.y + Math.round((controls.height + Theme.soundHeadLineRest - height) / 2)
        symbol: SoundNames.volume(Sound.output)
        text: Sound.muted ? qsTr("Turn the sound on") : qsTr("Mute everything")
        onClicked: Sound.muted = !Sound.muted
    }
    Column {
        id: controls

        x: mute.x + mute.width + Theme.soundHeadGap
        y: Theme.soundHeadTop
        width: parent.width - x - Theme.soundHeadPadding
        spacing: Theme.soundHeadTextGap

        Item {
            width: parent.width
            height: name.height

            Label {
                id: name

                width: parent.width - amount.width - Theme.soundHeadGap
                text: Sound.output.name || (Sound.available ? qsTr("No sound output") : qsTr("The sound service is not answering"))
                weight: 600
                // Some devices have long names.
                wrapMode: Text.Wrap
            }
            Label {
                id: amount

                visible: root.enabled
                x: parent.width - width
                text: qsTr("%1%").arg(Math.round(slider.value))
                color: Theme.ink2
                tabularDigits: true
                Accessible.ignored: true
            }
        }
        LevelSlider {
            id: slider

            width: parent.width
            label: qsTr("Volume of %1").arg(Sound.output.name)
            to: Sound.volumeLimit
            usual: 100
            level: Sound.muted ? 0 : Sound.volume
            onChosen: percent => Sound.volume = percent
            onSettled: Sound.play("volume")
        }
    }
    Rectangle {
        id: meter

        x: Theme.soundHeadPadding + Theme.soundMeterInset
        y: controls.y + controls.height + Theme.soundHeadLineRest + Theme.soundMeterTop
        width: parent.width - x - Theme.soundHeadPadding
        height: Theme.soundMeterHeight
        radius: height / 2
        color: Theme.fill2
        Accessible.ignored: true

        Rectangle {
            id: heard

            // Up at once, and down slowly: meter() of design/Ajustes.dc.html.
            property real shown: 0

            width: parent.width * Math.min(1, shown)
            height: parent.height
            radius: parent.radius
            color: Theme.accentColor("mare")

            FrameAnimation {
                running: Sound.metering && (Sound.level > 0 || heard.shown > .004)
                onTriggered: heard.shown += (Sound.level - heard.shown) * (Sound.level > heard.shown ? .5 : .12)
            }
        }
    }
}
