pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.App

// Any city that gives its name to a time zone, by its name or by its country.
AppDialog {
    id: root

    required property WorldClock world
    property list<city> found: []

    signal picked(zone: string)

    function ask() {
        field.clear()
        look()
        open()
        field.forceActiveFocus(Qt.TabFocusReason)
    }
    function look() {
        found = world.found(field.text)
        list.currentIndex = found.length > 0 ? 0 : -1
        list.positionViewAtBeginning()
    }
    function pick() {
        const chosen = found[list.currentIndex]
        if (chosen) {
            close()
            picked(chosen.zone)
        }
    }
    function step(by) {
        list.currentIndex = Math.max(0, Math.min(found.length - 1, list.currentIndex + by))
        list.positionViewAtIndex(list.currentIndex, ListView.Contain)
        list.currentItem?.Accessible.announce(list.currentItem.Accessible.name, Accessible.Polite)
    }

    title: qsTr("Add a city")
    text: qsTr("Search by the name of the city or of the country.")
    confirmation: qsTr("Add")
    ready: list.currentIndex >= 0
    onConfirmed: pick()

    SearchField {
        id: field

        implicitWidth: root.availableWidth
        label: qsTr("City or country")
        placeholder: label
        maximumLength: 60
        onEdited: root.look()
        Keys.onUpPressed: root.step(-1)
        Keys.onDownPressed: root.step(1)
    }
    ListView {
        id: list

        implicitWidth: root.availableWidth
        implicitHeight: Theme.applicationListHeight
        clip: true
        model: root.found
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        // The field keeps the keyboard, and its arrows move here.
        activeFocusOnTab: false
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Cities")

        delegate: T.AbstractButton {
            id: option

            required property int index
            required property city modelData
            readonly property bool isChosen: ListView.isCurrentItem

            width: ListView.view.width
            height: Theme.applicationRowHeight
            hoverEnabled: true
            focusPolicy: Qt.NoFocus
            text: `${modelData.name}, ${modelData.country}`
            Accessible.role: Accessible.ListItem
            Accessible.name: `${text}, ${modelData.time}`
            Accessible.selectable: true
            Accessible.selected: isChosen
            onClicked: list.currentIndex = index
            onDoubleClicked: root.pick()

            background: Rectangle {
                radius: Theme.fileRowRadius
                color: option.isChosen ? Theme.selection : option.hovered ? Theme.fill : "transparent"
            }
            contentItem: Item {
                Label {
                    id: name

                    x: Theme.fileRowPadding
                    width: Math.min(implicitWidth, time.x - 2 * Theme.fileRowIconGap - x)
                    height: parent.height
                    text: option.modelData.name
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
                Label {
                    x: name.x + name.width + Theme.fileRowIconGap
                    width: Math.max(0, time.x - Theme.fileRowIconGap - x)
                    height: parent.height
                    text: option.modelData.country
                    size: Theme.f1
                    color: Theme.ink3
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
                Label {
                    id: time

                    x: parent.width - Theme.fileRowPadding - width
                    height: parent.height
                    text: option.modelData.time
                    color: Theme.ink2
                    tabularDigits: true
                    Accessible.ignored: true
                }
            }
        }

        Label {
            parent: list
            visible: list.count === 0
            width: list.width
            height: list.height
            text: qsTr("No city with this name")
            color: Theme.ink3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        ScrollBar {
            parent: list
            x: list.width - width
            height: list.height
            orientation: Qt.Vertical
            size: list.visibleArea.heightRatio
            position: list.visibleArea.yPosition
            near: true
            onPositionChanged: {
                if (pressed) {
                    list.contentY = position * list.contentHeight
                }
            }
        }
    }
}
