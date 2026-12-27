pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// Who sent a notice, or the picture that came with it and who sent it in a corner.
Item {
    id: root

    required property notice entry
    property real iconSize: Theme.noticeIconSize
    readonly property bool pictured: entry.picture !== "" && picture.status === Image.Ready

    implicitWidth: iconSize
    implicitHeight: iconSize
    Accessible.ignored: true

    component Sender: ApplicationIcon {
        name: root.entry.ownIcon ? "" : root.entry.icon
        ownName: root.entry.ownIcon ? root.entry.icon : ""
        // The one of the notices for a sender without any, and for Orla.
        otherwise: "notices"
    }

    Sender {
        visible: !root.pictured
        iconSize: root.iconSize
    }
    Image {
        id: picture

        anchors.fill: parent
        source: root.entry.picture === "" ? "" : "image://notice/" + root.entry.picture
        sourceSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
    }
    Sender {
        visible: root.pictured && root.entry.application !== "" && root.entry.icon !== ""
        x: parent.width - width + Theme.noticeBadgeOffset
        y: parent.height - height + Theme.noticeBadgeOffset
        iconSize: Theme.noticeBadgeSize
    }
}
