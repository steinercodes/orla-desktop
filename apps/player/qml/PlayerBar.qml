import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Services

// What is below the stage: where it plays, the buttons, and the volume of the computer.
Rectangle {
    id: root

    required property bool narrow
    required property bool medium
    // Over a video, and not below it.
    required property bool floats

    readonly property bool isEmpty: Player.track.url.toString() === ""
    // Where it plays, or where the person holds it.
    readonly property real place: position.pressed ? position.value : Player.position
    // All of the row gets narrower together, as in the design.
    readonly property real room: width - 2 * Theme.mediaBarPadding
    readonly property real timeWidth: Theme.mediaTimeWidth - Theme.mediaTimeWidth * (2 * Theme.mediaTimeWidth + 2 * Theme.mediaTimeGap) / (room + 2 * Theme.mediaTimeWidth)

    implicitHeight: 1 + Theme.mediaBarTopPadding + Theme.sliderHeight + Theme.mediaButtonsTop + Theme.mediaPlaySize + Theme.mediaBarBottomPadding
    // The sheet has round corners.
    color: floats ? Theme.sheet : "transparent"

    Rectangle {
        width: parent.width
        height: 1
        color: Theme.line
    }
    Item {
        id: times

        x: Theme.mediaBarPadding
        y: 1 + Theme.mediaBarTopPadding
        width: root.room
        height: Theme.sliderHeight

        Label {
            id: now

            width: Math.max(implicitWidth, root.timeWidth)
            height: parent.height
            text: DurationText.position(root.place)
            size: Theme.f1
            color: Theme.ink2
            tabularDigits: true
        }
        Slider {
            id: position

            anchors.verticalCenter: parent.verticalCenter
            x: now.width + Theme.mediaTimeGap
            width: end.x - Theme.mediaTimeGap - x
            enabled: !root.isEmpty && Player.length > 0
            label: qsTr("Position")
            Accessible.description: qsTr("%1 of %2").arg(DurationText.spoken(root.place)).arg(DurationText.spoken(Player.length))
            to: Math.max(1, Player.length)
            // The hand goes to any place, so the steps are only here.
            Keys.onLeftPressed: Player.seek(Player.position - Theme.mediaStep)
            Keys.onRightPressed: Player.seek(Player.position + Theme.mediaStep)
            Accessible.onDecreaseAction: Player.seek(Player.position - Theme.mediaStep)
            Accessible.onIncreaseAction: Player.seek(Player.position + Theme.mediaStep)
            onMoved: {
                if (!pressed) {
                    Player.seek(value)
                } else if (Player.film && !look.running) {
                    look.start()
                }
            }
            onPressedChanged: {
                if (!pressed) {
                    look.stop()
                    Player.seek(value)
                }
            }

            Binding on value {
                when: !position.pressed
                value: Player.position
                restoreMode: Binding.RestoreNone
            }
            // The picture follows the hand, but not at every step of it.
            Timer {
                id: look

                interval: 100
                onTriggered: Player.seek(position.value)
            }
        }
        Label {
            id: end

            x: parent.width - width
            width: Math.max(implicitWidth, root.timeWidth)
            height: parent.height
            text: DurationText.position(Player.length)
            size: Theme.f1
            color: Theme.ink2
            tabularDigits: true
            horizontalAlignment: Text.AlignRight
        }
    }
    Row {
        id: buttons

        x: Math.round((parent.width - width) / 2)
        y: times.y + times.height + Theme.mediaButtonsTop
        height: Theme.mediaPlaySize
        spacing: Theme.mediaButtonsGap

        IconButton {
            visible: !root.narrow
            anchors.verticalCenter: parent.verticalCenter
            symbol: "shuffle"
            text: qsTr("Any order")
            checkable: true
            checked: Player.shuffled
            onToggled: Player.shuffled = checked
        }
        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            symbol: "prev"
            filled: true
            text: qsTr("Previous")
            enabled: !root.isEmpty
            onClicked: Player.previous()
        }
        Item {
            width: play.width + 2 * Theme.mediaPlayMargin
            height: parent.height

            Button {
                id: play

                x: Theme.mediaPlayMargin
                width: Theme.mediaPlaySize
                height: Theme.mediaPlaySize
                padding: 0
                primary: true
                radius: width / 2
                display: T.AbstractButton.IconOnly
                symbol: Player.playing ? "pause" : "play"
                symbolSize: Theme.mediaPlaySymbol
                filled: true
                text: Player.playing ? qsTr("Pause") : qsTr("Play")
                enabled: !root.isEmpty || Library.count > 0
                onClicked: Player.toggle()
            }
        }
        IconButton {
            anchors.verticalCenter: parent.verticalCenter
            symbol: "next"
            filled: true
            text: qsTr("Next")
            enabled: Player.canStep
            onClicked: Player.next()
        }
        IconButton {
            visible: !root.narrow
            anchors.verticalCenter: parent.verticalCenter
            symbol: "repeat"
            text: qsTr("Repeat")
            checkable: true
            checked: Player.repeats
            onToggled: Player.repeats = checked
        }
    }
    Item {
        id: loudness

        visible: !root.medium
        x: parent.width - width - Theme.mediaBarPadding
        y: buttons.y
        width: Theme.mediaVolumeWidth
        height: buttons.height

        IconButton {
            id: mute

            anchors.verticalCenter: parent.verticalCenter
            symbol: Sound.muted || Sound.volume === 0 ? "mute" : "vol"
            text: Sound.muted ? qsTr("Sound on") : qsTr("Mute")
            enabled: Sound.available
            onClicked: Sound.muted = !Sound.muted
        }
        LevelSlider {
            anchors.verticalCenter: parent.verticalCenter
            x: mute.width + Theme.mediaButtonsGap
            width: parent.width - x
            label: qsTr("Volume")
            enabled: Sound.available
            level: Sound.muted ? 0 : Sound.volume
            onChosen: percent => Sound.volume = percent
        }
    }
}
