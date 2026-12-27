import QtQuick
import Orla
import Orla.Services

// What is playing, in the quick panel.
Rectangle {
    id: root

    // Somebody wants to see the program that plays.
    signal clicked()

    implicitHeight: Math.max(info.implicitHeight, buttons.height + 2 * Theme.quickTileVerticalPadding)
    radius: Theme.quickTileRadius
    color: Theme.fill
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("What is playing")

    RoundRow {
        id: info

        width: buttons.x - Theme.quickTileGap
        height: parent.height
        text: Media.title
        note: Media.by
        acts: Media.canRaise
        leftPadding: Theme.quickTilePadding
        topPadding: Theme.quickTileVerticalPadding
        bottomPadding: Theme.quickTileVerticalPadding
        titleLeading: Theme.pageLeading
        onClicked: {
            if (acts) {
                root.clicked()
            }
        }
    }
    Row {
        id: buttons

        x: parent.width - width - Theme.quickTilePadding
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.quickTileGap

        IconButton {
            symbol: "prev"
            text: qsTr("Previous")
            enabled: Media.canGoPrevious
            onClicked: Media.previous()
        }
        IconButton {
            symbol: Media.playing ? "pause" : "play"
            filled: true
            text: Media.playing ? qsTr("Pause") : qsTr("Play")
            enabled: Media.canPlay
            onClicked: Media.toggle()
        }
        IconButton {
            symbol: "next"
            text: qsTr("Next")
            enabled: Media.canGoNext
            onClicked: Media.next()
        }
    }
}
