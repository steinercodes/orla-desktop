import QtQuick
import Orla
import Orla.Services
import Orla.Settings

// The start of design/Ajustes.dc.html: this computer, and how its desktop looks like.
Column {
    id: root

    spacing: Theme.pageSpacing
    // Again each time that the person comes back.
    onVisibleChanged: {
        if (visible) {
            Storage.look()
        }
    }
    Component.onCompleted: Storage.look()

    Rectangle {
        id: summary

        // As two items of a line that can wrap.
        readonly property real room: width - 2 * Theme.summaryPadding
        readonly property bool stacked: room < Theme.summaryPictureMinimumWidth + Theme.summaryGap + Theme.summaryTextWidth
        readonly property real spare: Math.max(0, room - Theme.summaryPictureMinimumWidth - Theme.summaryGap - Theme.summaryTextWidth)

        width: root.width
        height: (stacked ? picture.height + Theme.summaryGap + facts.height : Math.max(picture.height, facts.height)) + 2 * Theme.summaryPadding
        radius: Theme.summaryRadius
        color: Theme.fill

        Miniature {
            id: picture

            x: Theme.summaryPadding
            y: summary.stacked ? Theme.summaryPadding : Math.round((parent.height - height) / 2)
            width: Math.min(Theme.summaryPictureWidth, summary.stacked ? summary.room : Theme.summaryPictureMinimumWidth + summary.spare / 2)
        }
        Column {
            id: facts

            x: summary.stacked ? Theme.summaryPadding : picture.x + picture.width + Theme.summaryGap
            y: summary.stacked ? picture.y + picture.height + Theme.summaryGap : Math.round((parent.height - height) / 2)
            width: parent.width - x - Theme.summaryPadding

            Label {
                width: parent.width
                text: ComputerName.name
                size: Theme.summaryNameSize
                weight: 700
                letterSpacing: -.02
                leading: 1.25
                elide: Text.ElideRight
            }
            Item { width: 1; height: Theme.summaryNoteGap }
            Label {
                width: parent.width
                text: qsTr("Orla %1, style %2").arg(System.version).arg(StyleNames.inUse !== "" ? StyleNames.inUse : qsTr("custom"))
                color: Theme.ink2
                wrapMode: Text.Wrap
            }
            Item { width: 1; height: Theme.summaryButtonsTop }
            Button {
                text: qsTr("Change the style")
                symbol: "palette"
                primary: true
                onClicked: Guide.go("style")
            }
        }
    }
    CardGrid {
        width: root.width
        minimumWidth: Theme.tileMinimumWidth
        spacing: Theme.tileSpacing

        Tile {
            visible: Battery.present
            text: Battery.charging ? qsTr("%1%, charging").arg(Battery.percent) : qsTr("%1%").arg(Battery.percent)
            note: qsTr("Battery")
            symbol: "power"
            onClicked: Guide.go("power")
        }
        Tile {
            visible: Network.available
            text: Network.hasWifi && !Network.enabled && Network.cable === "connected" ? qsTr("Wired network") : NetworkNames.state
            note: qsTr("Network")
            symbol: NetworkNames.stateSymbol
            onClicked: Guide.go("net")
        }
        // The prototype has here how much the files take. To know that, all of them would be read each time.
        Tile {
            visible: Storage.places.length > 0
            text: qsTr("%1 free").arg(Storage.text(Storage.places[0]?.free ?? 0))
            note: qsTr("Storage")
            symbol: "disk"
            onClicked: Guide.go("store")
        }
        Tile {
            visible: Desks.available
            text: String(Desks.list.length)
            note: qsTr("Desktops")
            symbol: "windows"
            onClicked: Guide.go("desks")
        }
    }
}
