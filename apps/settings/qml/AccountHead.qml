pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// The person, and the pictures that they can have: the top of "Contas" in design/Ajustes.dc.html.
Rectangle {
    id: root

    readonly property real room: width - 2 * Theme.accountHeadPadding
    readonly property bool stacked: room < Theme.largeFaceSize + Theme.accountHeadGap + Theme.accountHeadTextWidth

    implicitHeight: (stacked ? face.height + Theme.accountHeadGap + facts.height : Math.max(face.height, facts.height))
        + 2 * Theme.accountHeadPadding
    radius: Theme.accountHeadRadius
    color: Theme.fill

    AccountPictureCopy { picture: face }
    AccountFace {
        id: face

        x: Theme.accountHeadPadding
        y: root.stacked ? Theme.accountHeadPadding : Math.round((parent.height - height) / 2)
        width: Theme.largeFaceSize
        letterSize: Theme.largeFaceLetter
        name: OwnAccount.name
        symbol: OwnAccount.symbol
        picture: OwnAccount.picture
        accent: OwnAccount.accent
    }
    Column {
        id: facts

        x: root.stacked ? Theme.accountHeadPadding : face.x + face.width + Theme.accountHeadGap
        y: root.stacked ? face.y + face.height + Theme.accountHeadGap : Math.round((parent.height - height) / 2)
        width: parent.width - x - Theme.accountHeadPadding

        Label {
            width: parent.width
            text: OwnAccount.name
            size: Theme.accountNameSize
            weight: 700
            letterSpacing: -.02
            leading: 1.25
            elide: Text.ElideRight
        }
        Label {
            width: parent.width
            text: AccountNames.entrance(Accounts.own.entrance)
            color: Theme.ink2
            wrapMode: Text.Wrap
        }
        Item { width: 1; height: Theme.smallFaceTop }
        Flow {
            width: parent.width
            spacing: Theme.smallFaceGap
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Picture of the account")

            Repeater {
                model: OwnAccount.choices

                FaceChoice {
                    required property string modelData

                    text: OwnAccount.titleOf(modelData)
                    name: OwnAccount.name
                    symbol: OwnAccount.symbolOf(modelData)
                    picture: OwnAccount.pictureOf(modelData)
                    accent: OwnAccount.accent
                    checked: OwnAccount.face === modelData || (modelData === "letter" && OwnAccount.face === "" && !face.pictured)
                    onClicked: AccountPreferences.face = modelData
                }
            }
        }
    }
}
