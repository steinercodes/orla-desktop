pragma ComponentBehavior: Bound
import QtQuick
import Orla

// .lkf in design/orla-kit.css: clock, date and cards. Any key, click or upward drag leads to the question.
Item {
    id: root

    required property date now
    required property string clock
    // LockContent of src/lock/reader, or null.
    required property var told
    required property Item blurredBackdrop

    signal proceed()
    signal noticeChosen(string id)

    readonly property bool corner: clock === "corner"
    readonly property int unread: told?.unread ?? 0
    readonly property var next: told?.next ?? ({})
    readonly property var media: told?.media ?? ({})
    readonly property bool hasNext: Boolean(next.title)
    readonly property bool hasMedia: Boolean(media.title)

    // As many cards as the design has room for, and never more than this screen has.
    readonly property int places: {
        const most = height < 720 && (clock === "stacked" || clock === "hands") ? 2 : 4
        const lines = Math.round(2 * Theme.f2 * Theme.pageLeading)
        const card = Math.max(Theme.lockCardIcon, lines) + 24
        // The line about the other notices, and the music, which is a little lower than the others.
        const more = unread > 0 ? Math.ceil(Theme.f1 * Theme.pageLeading) + cards.spacing : 0
        const free = lowest - highest - more + (hasMedia ? card - player.height : 0)
        return Math.max(0, Math.min(most, Math.floor((free + cards.spacing) / (card + cards.spacing))))
    }
    // Where they can be. Below the clock they have a margin while there is room for it, and never reach what is under them.
    readonly property real highest: corner ? 62 : face.y + face.height
    readonly property real lowest: corner && face.x + face.width >= cards.x - 14 ? face.y - 14 : corner ? height - 96 : hint.y - cards.spacing
    readonly property var notices: {
        const free = places - (hasMedia ? 1 : 0)
        const most = Math.min(free, Math.max(1, free - (hasNext && places > 2 ? 1 : 0)))
        return (told?.notices ?? []).slice(0, Math.max(0, most))
    }
    readonly property int hidden: Math.max(0, unread - notices.length)

    // Below the cards, so that they get their own clicks.
    MouseArea {
        id: area

        property real start: 0
        property real pull: 0

        anchors.fill: parent
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Unlock")
        Accessible.onPressAction: root.proceed()
        onPressed: mouse => {
            back.stop()
            start = mouse.y
            pull = 0
        }
        onPositionChanged: mouse => pull = Math.min(pull, mouse.y - start, 0)
        onReleased: {
            const moved = pull
            back.restart()
            if (moved > -6 || moved < -80) {
                root.proceed()
            }
        }
        onCanceled: back.restart()
        onWheel: wheel => {
            if (wheel.angleDelta.y < 0) {
                root.proceed()
            }
        }

        StageMotion {
            id: back

            target: area
            property: "pull"
            to: 0
        }
    }
    // Follows the pointer that drags it.
    Item {
        id: moved

        width: root.width
        height: root.height
        y: Theme.motionEnabled ? .8 * area.pull : 0
        opacity: Theme.motionEnabled ? Math.max(.15, 1 + area.pull / 340) : 1

        FaceClock {
            id: face

            x: root.corner ? 28 + 12 : (parent.width - width) / 2
            y: root.corner ? parent.height - 96 - 26 - height
                : low ? 44 : Math.floor(Math.min(104, Math.max(48, parent.height * .095)))
            now: root.now
            shape: root.clock
            room: Qt.size(root.width, root.height)
        }
        Column {
            id: cards

            x: root.corner ? parent.width - width - 20 : (parent.width - width) / 2
            y: root.corner ? 62 : Math.max(root.highest, parent.height - 96 - 12 - height)
            width: Math.min(Theme.lockCardsWidth, parent.width - (root.corner ? 40 : 56))
            spacing: Theme.lockCardsSpacing

            Repeater {
                // By their place, so that a new text does not take the focus from them.
                model: root.notices.length

                LockCard {
                    required property int index
                    readonly property var notice: root.notices[index] ?? ({})

                    width: cards.width
                    title: notice.title ?? ""
                    body: notice.body ?? ""
                    moment: notice.moment ?? ""
                    picture: notice.picture ?? ""
                    own: picture === "" ? notice.own || "notices" : ""
                    acts: true
                    blurredBackdrop: root.blurredBackdrop
                    onChosen: root.noticeChosen(notice.id)
                }
            }
            LockLabel {
                width: parent.width
                visible: root.hidden > 0
                horizontalAlignment: Text.AlignHCenter
                text: root.notices.length > 0 ? qsTr("and %n more notice(s)", "", root.hidden) : qsTr("%n notice(s)", "", root.hidden)
                size: Theme.f1
                weight: 550
                shadowOpacity: .6
                shadowSize: 8
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            LockCard {
                width: parent.width
                visible: root.hasNext && root.notices.length + (root.hasMedia ? 1 : 0) < root.places
                title: root.next.title ?? ""
                body: root.next.when ?? ""
                symbol: "calendar"
                blurredBackdrop: root.blurredBackdrop
            }
            LockCard {
                id: player

                width: parent.width
                visible: root.hasMedia && root.places > 0
                title: root.media.title ?? ""
                body: root.media.by ?? ""
                blurredBackdrop: root.blurredBackdrop
                controls: [
                    RoundButton {
                        symbol: "prev"
                        text: qsTr("Previous")
                        enabled: root.media.previous ?? false
                        onClicked: root.told.act("media:previous")
                    },
                    RoundButton {
                        symbol: root.media.playing ? "pause" : "play"
                        filled: true
                        text: root.media.playing ? qsTr("Pause") : qsTr("Play")
                        onClicked: root.told.act("media:toggle")
                    },
                    RoundButton {
                        symbol: "next"
                        text: qsTr("Next")
                        enabled: root.media.next ?? false
                        onClicked: root.told.act("media:next")
                    }
                ]

                // A click that misses a button is not one to enter.
                MouseArea {
                    z: -1
                    anchors.fill: parent
                }
            }
        }
    }

    Item {
        id: hint

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 22
        width: tip.width + 36
        height: tip.height + 30
        visible: root.width >= 1000

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 8
            width: 44
            height: 4
            radius: 2
            color: Qt.alpha(Theme.lockInk, .75)
        }
        LockLabel {
            id: tip

            anchors.horizontalCenter: parent.horizontalCenter
            y: 22
            text: qsTr("Click, slide or press a key")
            weight: 550
            shadowOpacity: .6
            shadowSize: 8
        }
    }
}
