pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla

// .lkm in design/orla-kit.css.
FocusScope {
    id: root

    required property var entries // [{text, symbol, checked(), run()}]. Without a state, "checked" is missing.
    required property Item blurredBackdrop

    signal dismissed

    implicitWidth: Math.max(Theme.lockMenuWidth, rows.implicitWidth + 12)
    implicitHeight: rows.implicitHeight + 12
    Accessible.role: Accessible.PopupMenu

    Keys.onEscapePressed: dismissed()

    // Around the ends, as in the other menus of Orla.
    function moveTo(index: int) {
        buttons.itemAt((index + buttons.count) % buttons.count).forceActiveFocus(Qt.TabFocusReason)
    }

    // "rise" of design/orla-kit.css.
    ParallelAnimation {
        running: Theme.motionEnabled

        NumberAnimation { target: root; property: "opacity"; from: 0; to: 1; duration: 200 }
        NumberAnimation { target: slide; property: "y"; from: 16; to: 0; duration: 200; easing.type: Easing.BezierSpline; easing.bezierCurve: Theme.easingCurve }
        NumberAnimation { target: root; property: "scale"; from: .985; to: 1; duration: 200 }
    }
    transform: Translate { id: slide }

    GlassSurface {
        anchors.fill: parent
        blurredBackdrop: root.blurredBackdrop
        radius: Theme.lockMenuRadius
        tint: Theme.lockMenuGlass
    }
    Column {
        id: rows

        x: 6
        y: 6
        width: parent.width - 12

        Repeater {
            id: buttons

            model: root.entries

            T.Button {
                id: row

                required property var modelData
                required property int index
                readonly property bool on: modelData.checked?.() ?? false

                width: parent.width
                implicitWidth: label.implicitWidth + 100
                implicitHeight: Theme.lockMenuRow
                focus: index === 0
                hoverEnabled: true
                text: modelData.text
                Accessible.role: Accessible.MenuItem
                Accessible.name: text
                Accessible.checkable: modelData.checked !== undefined
                Accessible.checked: on
                // The button writes over both when an assistive program starts, or if there already is one.
                Accessible.onCheckableChanged: Accessible.checkable = modelData.checked !== undefined
                Accessible.onCheckedChanged: Accessible.checked = Qt.binding(() => on)
                Keys.onDownPressed: root.moveTo(index + 1)
                Keys.onUpPressed: root.moveTo(index - 1)
                Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
                Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
                onClicked: modelData.run()

                background: Rectangle {
                    radius: Theme.lockMenuRowRadius
                    color: Qt.alpha(Theme.lockInk, row.hovered || row.activeFocus ? .16 : 0)
                    border.width: row.activeFocus ? 2 : 0
                    border.color: Theme.lockInk
                }
                contentItem: Item {
                    Icon {
                        x: 13
                        anchors.verticalCenter: parent.verticalCenter
                        name: row.modelData.symbol
                        iconColor: Theme.lockInk
                    }
                    LockLabel {
                        id: label

                        x: 43
                        anchors.verticalCenter: parent.verticalCenter
                        text: row.text
                    }
                    Icon {
                        anchors.right: parent.right
                        anchors.rightMargin: 13
                        anchors.verticalCenter: parent.verticalCenter
                        visible: row.on
                        name: "check"
                        iconColor: Theme.lockInk
                    }
                }
            }
        }
    }
}
