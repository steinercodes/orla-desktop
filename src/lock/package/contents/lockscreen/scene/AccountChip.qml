import QtQuick
import QtQuick.Templates as T
import Orla

// .lku in design/orla-kit.css.
T.Button {
    id: root

    required property var account // {name, picture}
    required property Item blurredBackdrop

    implicitWidth: Math.min(210, row.implicitWidth + 23)
    implicitHeight: Theme.lockControlHeight
    hoverEnabled: true
    focusPolicy: Qt.TabFocus
    text: qsTr("Enter as %1").arg(account.name)
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: GlassSurface {
        blurredBackdrop: root.blurredBackdrop
        radius: height / 2

        Rectangle {
            anchors.fill: parent
            radius: height / 2
            color: Qt.alpha(Theme.lockInk, root.hovered ? .17 : 0)
        }
        LockFocusRing {
            shown: root.visualFocus
            radius: height / 2
        }
    }
    contentItem: Item {
        Row {
            id: row

            x: 6
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            AccountFace {
                width: 36
                name: root.account.name
                picture: root.account.picture ?? ""
                letterSize: 15
            }
            LockLabel {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, 210 - 6 - 36 - 10 - 17)
                text: root.account.name
                weight: 600
                elide: Text.ElideRight
            }
        }
    }
}
