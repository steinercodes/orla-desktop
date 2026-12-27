pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App

// A row of a section, from its description in Section.qml.
SettingsRow {
    id: root

    required property var row
    required property AppMenu menu

    // A search led here. With the keyboard, its control gets the focus.
    function mark(byKeyboard) {
        flash.restart()
        const control = nextItemInFocusChain(true)
        if (byKeyboard) {
            for (let one = control; one; one = one.parent) {
                if (one === root) {
                    control.forceActiveFocus(Qt.TabFocusReason)
                }
            }
        }
    }

    // A control as wide as the row has no text beside it.
    title: row?.wide ? "" : row?.title ?? ""
    note: row?.reason || (row?.note ?? "")
    symbol: row?.symbol ?? ""
    loose: row?.controls[0]?.kind === "colors"
    textWidth: Theme.wideRowTextWidth
    // Its controls follow the width of the page, and not the contrary.
    implicitWidth: 0
    picture: [
        ApplicationIcon {
            visible: (root.row?.icon ?? "") !== ""
            iconSize: visible ? Theme.rowPictureSize : 0
            name: root.row?.ownIcon ? "" : root.row?.icon ?? ""
            ownName: root.row?.ownIcon ? root.row.icon : ""
        },
        AccountFace {
            visible: root.row?.face !== undefined
            width: visible ? Theme.rowFaceSize : 0
            letterSize: Theme.smallFaceLetter
            name: root.row?.face?.name ?? ""
            picture: root.row?.face?.picture ?? ""
        }
    ]

    Flow {
        id: controls

        readonly property real needed: {
            let sum = 0
            for (let i = 0; i < parts.count; ++i) {
                sum += (parts.itemAt(i)?.width ?? 0) + (i > 0 ? spacing : 0)
            }
            return sum
        }
        readonly property real tallest: {
            let most = 0
            for (let i = 0; i < parts.count; ++i) {
                most = Math.max(most, (parts.itemAt(i) as SettingControl)?.ownHeight ?? 0)
            }
            return most
        }

        width: Math.min(needed, root.controlRoom)
        spacing: Theme.rowGap
        // Icon buttons have this space inside of them.
        enabled: !root.row?.reason

        Repeater {
            id: parts

            model: root.row?.controls.length ?? 0

            SettingControl {
                lineHeight: controls.tallest
                required property int index

                spec: root.row?.controls[index]
                title: root.row?.title ?? ""
                room: root.controlRoom
                menu: root.menu
            }
        }
    }
    Rectangle {
        id: glow

        parent: root
        z: -1
        anchors.fill: parent
        anchors.margins: -Theme.markRoom
        color: Theme.selection2
        opacity: 0

        SequentialAnimation {
            id: flash

            PropertyAction { target: glow; property: "opacity"; value: 1 }
            PauseAnimation { duration: Theme.markDuration * Theme.markHold }
            NumberAnimation { target: glow; property: "opacity"; to: 0; duration: Theme.markDuration * (1 - Theme.markHold) }
        }
    }
}
