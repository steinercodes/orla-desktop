pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Shell
import "rules.mjs" as Rules

// Places for a window, and where else it can be: the panel of the button to maximize, in design/Main.dc.html.
FocusScope {
    id: root

    required property windowInfo target
    required property var desktops

    // Something was done, and there is no more need for the panel.
    signal finished()

    function focusFirst() {
        nextItemInFocusChain().forceActiveFocus(Qt.TabFocusReason)
    }

    // First closes the panel, which then forgets its window, so that the window can take the keyboard.
    function act(action) {
        const window = target.id
        finished()
        action(window)
    }

    component Option: SideItem {
        id: option

        property bool on: false

        width: options.width
        strong: true
        lit: false
        Accessible.role: Accessible.CheckBox
        checkable: true
        checked: on
        // A click changes it before the window does.
        onClicked: checked = Qt.binding(() => on)

        Icon {
            anchors.right: parent.right
            anchors.rightMargin: Theme.sideItemPadding
            anchors.verticalCenter: parent.verticalCenter
            visible: option.on
            name: "check"
            iconSize: Theme.smallIconSize
        }
    }

    implicitWidth: Theme.layoutsWidth
    implicitHeight: options.implicitHeight + 2 * Theme.panelPadding
    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Organize the window")

    Glass {
        anchors.fill: parent
        radius: Theme.panelRadius
        density: Theme.panelDensity
    }
    Column {
        id: options

        x: Theme.panelPadding
        y: Theme.panelPadding
        width: parent.width - 2 * x

        Grid {
            id: grid

            readonly property real cell: (options.width - (columns - 1) * spacing) / columns

            columns: 3
            spacing: Theme.layoutGap

            Repeater {
                model: Rules.layouts

                Rectangle {
                    id: layout

                    required property var modelData

                    width: grid.cell
                    height: width / Theme.layoutRatio
                    radius: Theme.layoutRadius
                    color: Theme.fill

                    Repeater {
                        model: layout.modelData

                        T.AbstractButton {
                            id: zone

                            required property int index
                            required property var modelData

                            x: modelData[0] * layout.width + Theme.layoutZoneMargin
                            y: modelData[1] * layout.height + Theme.layoutZoneMargin
                            width: modelData[2] * layout.width - 2 * Theme.layoutZoneMargin
                            height: modelData[3] * layout.height - 2 * Theme.layoutZoneMargin
                            hoverEnabled: true
                            text: qsTr("Place it in space %1 of %2").arg(index + 1).arg(layout.modelData.length)
                            Accessible.role: Accessible.Button
                            Accessible.name: text
                            Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
                            Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
                            onClicked: {
                                const rest = layout.modelData.filter((place, i) => i !== index)
                                root.act(window => WindowPlaces.take(window, modelData, rest))
                            }

                            background: Rectangle {
                                radius: Theme.layoutZoneRadius
                                color: zone.hovered || zone.visualFocus ? Theme.accent : Theme.fill2

                                InnerLine {
                                    border.color: Theme.line2
                                }
                                Behavior on color {
                                    enabled: Theme.motionEnabled
                                    ColorTransition { duration: Theme.pressDuration }
                                }
                            }
                        }
                    }
                }
            }
        }
        Item {
            width: parent.width
            height: Theme.layoutsLineTop + 1 + Theme.layoutsLineBottom

            Rectangle {
                x: Theme.layoutsLineInset
                y: Theme.layoutsLineTop
                width: parent.width - 2 * x
                height: 1
                color: Theme.controlLine
            }
        }
        Option {
            text: qsTr("Always visible")
            symbol: "pin"
            on: root.target.keptAbove
            onClicked: Shell.setKeptAbove(root.target.id, !root.target.keptAbove)
        }
        Option {
            text: qsTr("On all desktops")
            symbol: "windows"
            on: root.target.desktops.length === 0
            onClicked: Shell.moveTo(root.target.id, on ? Shell.currentDesktop : "")
        }
        Item {
            width: parent.width
            height: Theme.layoutsDesktopsTop + Theme.layoutsPageSize

            Label {
                x: Theme.sideItemPadding
                y: Theme.layoutsDesktopsTop
                height: Theme.layoutsPageSize
                text: qsTr("Move to")
                color: Theme.ink2
            }
            Row {
                anchors.right: parent.right
                anchors.rightMargin: Theme.layoutsDesktopsEnd
                y: Theme.layoutsDesktopsTop
                spacing: Theme.layoutsPageGap

                Repeater {
                    model: root.desktops

                    PageButton {
                        required property desktopInfo entry
                        required property int index

                        text: entry.name
                        label: String(index + 1)
                        current: root.target.desktops.length === 1 && root.target.desktops[0] === entry.id
                        width: Theme.layoutsPageSize
                        height: Theme.layoutsPageSize
                        onClicked: root.act(window => Shell.moveTo(window, entry.id))
                    }
                }
                PageButton {
                    text: qsTr("New desktop")
                    symbol: "plus"
                    width: Theme.layoutsPageSize
                    height: Theme.layoutsPageSize
                    Accessible.role: Accessible.Button
                    checkable: false
                    onClicked: root.act(window => Shell.moveToNew(window))
                }
            }
        }
    }
}
