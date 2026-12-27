import QtQuick
import Orla
import Orla.Services

// A song or a video in the side.
SideItem {
    id: root

    required property track entry
    // The one of the stage.
    required property bool current
    required property bool playing

    readonly property string length: entry.length > 0 ? DurationText.position(entry.length) : ""

    // The place is one of the window.
    signal menuWanted(x: real, y: real, byKeyboard: bool)

    function openMenu(position, byKeyboard) {
        const place = mapToItem(null, position)
        menuWanted(place.x, place.y, byKeyboard)
    }

    implicitHeight: Theme.trackHeight
    symbol: current && playing ? "vol" : entry.video ? "video" : "music"
    text: entry.title
    count: length
    lit: current
    Accessible.description: [entry.by, length === "" ? "" : DurationText.spoken(entry.length), current && playing ? qsTr("Playing") : ""]
        .filter(part => part !== "").join(", ")
    Keys.onMenuPressed: openMenu(Qt.point(Theme.sideItemPadding, height), true)

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: point => root.openMenu(point.position, false)
    }
    TapHandler {
        acceptedDevices: PointerDevice.TouchScreen
        onLongPressed: root.openMenu(point.position, false)
    }
}
