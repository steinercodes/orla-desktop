import QtQuick
import Orla
import Orla.Portal

// Says who sees the screen: .tn of design/orla-kit.css with the mark of .tile. It becomes only its mark after a while,
// so that it does not cover the work, and opens again under the pointer. It never goes away before the sharing.
Item {
    id: root

    required property activeShare entry
    property bool open: true

    signal stopped()

    readonly property bool wide: open || hover.hovered || closing.running
    readonly property string body: qsTr("%1 sees “%2”").arg(entry.application).arg(entry.source)
    readonly property int smallest: Theme.roundSize + 2 * Theme.noticePadding

    width: wide ? Theme.noticeWidth : smallest
    height: wide ? Math.max(mark.height, words.implicitHeight, stop.height) + 2 * Theme.noticePadding : smallest
    Accessible.role: Accessible.AlertMessage
    Accessible.name: qsTr("Screen shared") + ". " + body

    Behavior on width {
        enabled: Theme.motionEnabled
        NumberAnimation {
            duration: Theme.noticeDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
    }
    Timer {
        interval: Theme.sharingOpenTime
        running: root.open
        onTriggered: root.open = false
    }
    // It waits a little for a pointer that slipped out.
    Timer {
        id: closing

        interval: Theme.sharingCloseTime
    }
    HoverHandler {
        id: hover

        onHoveredChanged: {
            if (!hovered) {
                closing.restart()
            }
        }
    }
    Glass {
        anchors.fill: parent
        radius: Theme.noticeRadius
        density: Theme.noticeDensity
    }
    Rectangle {
        id: mark

        x: Theme.noticePadding
        // It stands still when the rest closes, because the notices grow from the bottom.
        y: root.height - height - Theme.noticePadding
        width: Theme.roundSize
        height: width
        radius: width / 2
        color: Theme.accent

        Icon {
            anchors.centerIn: parent
            name: "eye"
            iconSize: Theme.iconSize
            iconColor: Theme.accentInk
        }
    }
    Item {
        x: mark.x + mark.width
        width: root.width - x
        height: parent.height
        clip: true
        visible: root.width > root.smallest

        Column {
            id: words

            x: Theme.noticeGap
            y: Theme.noticePadding
            width: stop.x - Theme.noticeGap - x

            Label {
                width: parent.width
                text: qsTr("Screen shared")
                weight: 650
                leading: Theme.noticeTitleLeading
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                width: parent.width
                text: root.body
                color: Theme.ink2
                leading: Theme.noticeLeading
                wrapMode: Text.Wrap
                maximumLineCount: 4
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
        Button {
            id: stop

            objectName: "stop"
            // Where it is with the whole width, so that it does not move under the pointer.
            x: Theme.noticeWidth - parent.x - width - Theme.noticePadding
            // Straight beside the mark, where the pointer is when it opened the rest.
            y: mark.y + Math.round((mark.height - height) / 2)
            text: qsTr("Stop")
            Accessible.description: root.body
            onClicked: root.stopped()
        }
    }
}
