pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Shell

// The virtual desktops: .pgs and .pg of design/orla-kit.css. The wheel goes to the next one.
FocusScope {
    id: root

    required property var desktops
    required property string current
    // The one in the dock is a little different: .pg outside of .isl.
    property bool inDock: false

    signal chosen(desktop: string)
    signal stepped(step: int)
    signal menuRequested(desktop: desktopInfo, item: Item)

    implicitWidth: row.implicitWidth + 2 * Theme.pagerPadding
    implicitHeight: Theme.islandButtonHeight
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Virtual desktops")

    WheelHandler {
        property double last: 0

        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            const now = Date.now()
            if (now - last > 260 && event.angleDelta.y !== 0) {
                last = now
                root.stepped(event.angleDelta.y < 0 ? 1 : -1)
            }
        }
    }
    Row {
        id: row

        x: Theme.pagerPadding
        anchors.verticalCenter: parent.verticalCenter
        spacing: Theme.pagerSpacing

        Repeater {
            model: root.desktops

            PageButton {
                id: page

                required property desktopInfo entry
                required property int index

                text: entry.name
                label: String(index + 1)
                current: entry.id === root.current
                raised: !root.inDock
                width: current ? Theme.currentPageWidth : Theme.pageWidth
                focus: current
                onClicked: root.chosen(entry.id)
                Keys.onMenuPressed: root.menuRequested(entry, page)

                Behavior on width {
                    enabled: Theme.motionEnabled
                    NumberAnimation {
                        duration: Theme.mediumDuration
                        easing.type: Easing.BezierSpline
                        easing.bezierCurve: Theme.easingCurve
                    }
                }
                TapHandler {
                    acceptedButtons: Qt.RightButton
                    onTapped: root.menuRequested(page.entry, page)
                }
            }
        }
    }
}
