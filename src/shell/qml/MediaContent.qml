import QtQuick
import Orla
import Orla.Services

// What is playing, on the desktop: .wgt in design/Main.dc.html. Only there while a program has something loaded.
Glass {
    id: root

    signal clicked()

    implicitWidth: Theme.widgetWidth
    implicitHeight: (Theme.f2 + Theme.f1) * Theme.pageLeading + 2 * Theme.mediaWidgetVerticalPadding
    radius: Theme.widgetRadius
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTranslate("MediaTile", "What is playing")

    RoundRow {
        id: info

        x: Theme.mediaWidgetPadding
        width: buttons.x - Theme.mediaWidgetGap - x
        height: parent.height
        text: Media.title
        note: Media.by
        titleLeading: Theme.pageLeading
        noteSize: Theme.f1
        focusPolicy: Qt.NoFocus
        onClicked: root.clicked()
    }
    Row {
        id: buttons

        x: parent.width - width - Theme.mediaWidgetPadding
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.mediaWidgetGap

        IconButton {
            symbol: Media.playing ? "pause" : "play"
            filled: true
            text: Media.playing ? qsTranslate("MediaTile", "Pause") : qsTranslate("MediaTile", "Play")
            enabled: Media.canPlay
            focusPolicy: Qt.NoFocus
            onClicked: Media.toggle()
        }
        IconButton {
            symbol: "next"
            text: qsTranslate("MediaTile", "Next")
            enabled: Media.canGoNext
            focusPolicy: Qt.NoFocus
            onClicked: Media.next()
        }
    }
}
