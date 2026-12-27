import QtQuick
import Orla
import Orla.Settings
import Orla.Shell

// Something to learn, with a small desktop that shows it over and over until the person does it here.
Item {
    id: root

    required property string title
    required property string note
    required property bool here
    property list<string> keys: []
    property bool done: false
    // What moves in the small desktop, which has "stage" as its size and "time" as its moment.
    default property alias content: inside.data
    readonly property alias stage: inside
    // What takes the pointer: a picture with round corners cannot.
    property alias hands: over.data
    readonly property bool plays: here && !done && Theme.motionEnabled
    // From 0 to 1, and again. Without movement, a moment that tells the most.
    property real time: .7

    // From 0 to 1 between two moments, softly.
    function between(from, to) {
        const part = Math.max(0, Math.min(1, (time - from) / (to - from)))
        return part * part * (3 - 2 * part)
    }
    function mix(from, to, part) {
        return from + (to - from) * part
    }

    implicitHeight: texts.y + texts.height
    Accessible.role: Accessible.StaticText
    Accessible.name: [title, note, done ? qsTr("Done") : ""].filter(Boolean).join(". ")
    onDoneChanged: {
        if (done) {
            time = .7
            pop.restart()
        }
    }

    NumberAnimation on time {
        running: root.plays
        from: 0
        to: 1
        duration: Theme.welcomeMoveDuration
        loops: Animation.Infinite
    }
    Item {
        id: frame

        width: parent.width
        height: Math.round(width * 10 / 16)

        RoundedClip {
            anchors.fill: parent
            radius: Theme.pictureRadius

            Image {
                anchors.fill: parent
                source: Wallpapers.picture(Desktop.wallpaper, Theme.dark)
                sourceSize.width: 480
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }
            Item {
                id: inside

                anchors.fill: parent
            }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -border.width
            radius: Theme.pictureRadius + border.width
            color: "transparent"
            border.width: root.done ? Theme.chosenCardLine : 1
            border.color: root.done ? Theme.accent : Theme.controlLine
        }
        Item {
            id: over

            anchors.fill: parent
        }
        Rectangle {
            id: badge

            x: parent.width - width - Theme.welcomeBadgeMargin
            y: Theme.welcomeBadgeMargin
            width: Theme.welcomeBadgeSize
            height: width
            radius: width / 2
            visible: root.done
            color: Theme.accent

            Icon {
                anchors.centerIn: parent
                name: "check"
                iconSize: Theme.smallIconSize
                iconColor: Theme.accentInk
                strokeWidth: 2.4
            }
            NumberAnimation {
                id: pop

                target: badge
                property: "scale"
                from: Theme.motionEnabled ? 0 : 1
                to: 1
                duration: Theme.welcomePopDuration
                easing.type: Easing.OutBack
            }
        }
    }
    Column {
        id: texts

        y: frame.height + Theme.cardTextGap + 1
        width: parent.width
        spacing: Theme.pageTitleSpacing

        Label {
            width: parent.width
            text: root.title
            weight: 650
            wrapMode: Text.Wrap
            Accessible.ignored: true
        }
        Label {
            width: parent.width
            text: root.note
            size: Theme.f1
            leading: 1.35
            color: Theme.ink2
            wrapMode: Text.Wrap
            Accessible.ignored: true
        }
        Row {
            visible: root.keys.length > 0
            spacing: Theme.keyButtonSpacing

            Repeater {
                model: root.keys

                KeyCap {
                    required property string modelData

                    text: modelData
                }
            }
        }
    }
}
