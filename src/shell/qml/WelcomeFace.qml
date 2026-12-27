pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services
import Orla.Shell

// Who the person is, for everybody who sees the menu, the lock screen and the login.
WelcomePage {
    id: root

    title: qsTr("How do you want to appear?")
    note: qsTr("This picture is with your name in the menu, on the lock screen and at the entrance.")

    AccountPictureCopy { picture: face }
    AccountFace {
        id: face

        anchors.horizontalCenter: parent.horizontalCenter
        width: Theme.welcomeFaceSize
        letterSize: Theme.welcomeFaceLetter
        name: OwnAccount.name
        symbol: OwnAccount.symbol
        picture: OwnAccount.picture
        accent: OwnAccount.accent

        OuterShadow {
            z: -1
            radius: parent.radius
            layers: Theme.shadow2
        }
        Connections {
            target: OwnAccount
            function onFaceChanged() { pop.restart() }
        }
        SequentialAnimation {
            id: pop

            NumberAnimation {
                target: face
                property: "scale"
                from: Theme.motionEnabled ? Theme.welcomePopScale : 1
                to: 1
                duration: Theme.welcomePopDuration
                easing.type: Easing.OutBack
            }
        }
    }
    Label {
        width: parent.width
        text: OwnAccount.name
        size: Theme.accountNameSize
        weight: 700
        letterSpacing: -.02
        leading: 1.25
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
    }
    Item { width: 1; height: 1 }
    Flow {
        id: faces

        readonly property int most: Math.floor((parent.width + spacing) / (Theme.welcomeSmallFaceSize + spacing))
        readonly property int columns: Math.min(most, OwnAccount.choices.length)

        function go(step) {
            const all = Array.from(children).filter(child => child instanceof FaceChoice)
            all[all.findIndex(one => one.activeFocus) + step]?.forceActiveFocus(Qt.TabFocusReason)
        }

        anchors.horizontalCenter: parent.horizontalCenter
        width: columns * Theme.welcomeSmallFaceSize + (columns - 1) * spacing
        spacing: Theme.cardSpacing
        Accessible.role: Accessible.Grouping
        Accessible.name: qsTr("Picture of the account")
        Keys.onLeftPressed: go(-1)
        Keys.onRightPressed: go(1)

        Repeater {
            model: OwnAccount.choices

            FaceChoice {
                required property string modelData

                implicitWidth: Theme.welcomeSmallFaceSize
                implicitHeight: Theme.welcomeSmallFaceSize
                letterSize: Theme.f4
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
    Item { width: 1; height: 1 }
}
