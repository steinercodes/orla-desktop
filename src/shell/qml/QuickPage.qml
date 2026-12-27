import QtQuick
import Orla

// A page of the quick panel, over its first one: .qpg of design/orla-kit.css, with the header and the foot that
// design/Main.dc.html gives to all of them.
Column {
    id: root

    default property alias sections: middle.data
    property string title: ""
    // The section of the settings with the rest.
    property string foot: ""
    readonly property Item first: back
    // What some of them have beside the title: to look for what is near, and to turn all of it on.
    property bool canSearch: false
    property alias searching: search.busy
    property bool hasSwitch: false
    property bool on: false

    signal backRequested()
    signal settingsRequested()
    signal searchRequested()
    signal switched(on: bool)

    spacing: Theme.quickSpacing
    transform: Translate { id: shift }

    ParallelAnimation {
        running: Theme.motionEnabled && root.visible

        NumberAnimation {
            target: root
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.quickPageDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
        NumberAnimation {
            target: shift
            property: "x"
            from: Theme.quickPageShift
            to: 0
            duration: Theme.quickPageDuration
            easing.type: Easing.BezierSpline
            easing.bezierCurve: Theme.easingCurve
        }
    }
    Row {
        id: header

        width: parent.width
        spacing: Theme.quickHeaderGap

        IconButton {
            id: back

            symbol: "left"
            text: qsTr("Back")
            onClicked: root.backRequested()
        }
        Label {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - back.width - parent.spacing - (search.visible ? search.width + parent.spacing : 0)
                - (root.hasSwitch ? whole.width + parent.spacing : 0)
            text: root.title
            size: Theme.f3
            weight: 650
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
        }
        IconButton {
            id: search

            visible: root.canSearch
            symbol: "refresh"
            text: qsTr("Search")
            onClicked: root.searchRequested()
        }
        Item {
            id: whole

            visible: root.hasSwitch
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.switchWidth + 2 * Theme.quickSwitchMargin
            height: Theme.switchHeight

            Switch {
                x: Theme.quickSwitchMargin
                text: root.title
                checked: root.on
                onToggled: {
                    root.switched(checked)
                    checked = Qt.binding(() => root.on)
                }
            }
        }
    }
    Column {
        id: middle

        width: parent.width
        spacing: Theme.quickSpacing
    }
    Item {
        width: parent.width
        height: Theme.quickFootHeight

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.controlLine
        }
        SideItem {
            y: 1
            width: parent.width
            height: parent.height - 1
            symbol: "sliders"
            text: root.foot
            strong: true
            Accessible.role: Accessible.Button
            onClicked: root.settingsRequested()

            Icon {
                anchors.right: parent.right
                anchors.rightMargin: Theme.sideItemPadding
                anchors.verticalCenter: parent.verticalCenter
                name: "right"
                iconSize: Theme.smallIconSize
                iconColor: Theme.ink
            }
        }
    }
}
