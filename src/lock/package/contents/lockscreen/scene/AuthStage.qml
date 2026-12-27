import QtQuick
import QtQuick.Templates as T
import Orla
import ".."

// .lka in design/orla-kit.css: who is asked, and the question of the system. Has nothing specific to the lock, so that
// a login screen can use it with another conversation.
FocusScope {
    id: root

    required property LockSession session
    required property date now
    required property string userName
    property var portrait: ({}) // {symbol, picture, accent}
    required property Item blurredBackdrop
    // What is happening, in the place of the question.
    property string notice: ""

    readonly property bool tall: height >= 760

    // Where the person can answer.
    function settleFocus() {
        (session.waiting ? enter : field).forceActiveFocus()
    }

    // The size of the screen never makes the question unreachable: without room, the clock goes first.
    Column {
        id: content

        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.floor(46 + (root.height - 46 - 78 - height) / 2)
        spacing: root.height <= 640 ? 10 : 16

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            bottomPadding: root.tall ? 26 : 2
            spacing: 6
            visible: root.height >= 520

            LockLabel {
                anchors.horizontalCenter: parent.horizontalCenter
                text: LockText.time(root.now)
                size: root.tall ? 60 : 30
                leading: 1
                letterSpacing: -.04
                tabularDigits: true
                shadowOpacity: .45
                shadowSize: 12
            }
            LockLabel {
                anchors.horizontalCenter: parent.horizontalCenter
                text: LockText.longDate(root.now)
                size: Theme.f3
                weight: 550
                shadowOpacity: .45
                shadowSize: 12
            }
        }
        AccountFace {
            id: circle

            anchors.horizontalCenter: parent.horizontalCenter
            width: root.tall ? 116 : 92
            name: root.userName
            symbol: root.portrait.symbol ?? ""
            picture: root.portrait.picture ?? ""
            accent: root.portrait.accent ?? "mare"
            letterSize: 40

            LayeredShadow {
                z: -1
                anchors.margins: -4
                radius: circle.radius + 4
                layers: LockEffects.available ? [{ y: 12, blur: 34, color: Theme.lockFaceShadow }] : []
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: -4
                radius: width / 2
                color: "transparent"
                border.width: 4
                border.color: Qt.alpha(Theme.lockInk, .85)
            }
        }
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: 5

            LockLabel {
                anchors.horizontalCenter: parent.horizontalCenter
                text: LockText.greeting(root.now, root.userName)
                size: 25 * Theme.textFactor
                weight: 700
                leading: 1.2
                letterSpacing: -.02
            }
            LockLabel {
                id: status

                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(420, root.width - 40)
                height: Math.max(21, implicitHeight)
                text: root.notice || root.session.status
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                Accessible.role: Accessible.StaticText
                Accessible.name: text
                onTextChanged: Accessible.announce(text, Accessible.Assertive)
            }
        }
        Column {
            id: form

            property real shift: 0

            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(320, root.width * .82)
            spacing: 12
            visible: root.notice === ""
            transform: Translate { x: form.shift }

            AnswerField {
                id: field

                width: parent.width
                focus: true
                visible: !root.session.waiting
                session: root.session
                blurredBackdrop: root.blurredBackdrop
            }
            EnterButton {
                id: enter

                width: parent.width
                text: root.session.checking ? qsTr("Checking…") : qsTr("Enter")
                enabled: root.session.canAnswer
                onClicked: root.session.submit()
            }
            SequentialAnimation {
                id: shake

                NumberAnimation { target: form; property: "shift"; to: -11; duration: 84 }
                NumberAnimation { target: form; property: "shift"; to: 9; duration: 84 }
                NumberAnimation { target: form; property: "shift"; to: -6; duration: 84 }
                NumberAnimation { target: form; property: "shift"; to: 4; duration: 84 }
                NumberAnimation { target: form; property: "shift"; to: 0; duration: 84 }
            }
            Connections {
                target: root.session

                function onRejectedChanged() {
                    if (root.session.rejected && Theme.motionEnabled) {
                        shake.restart()
                    }
                }
                function onWaitingChanged() {
                    if (root.activeFocus) {
                        root.settleFocus()
                    }
                }
            }
        }
        LockLabel {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: field.capsLock && root.session.secret && form.visible && !root.session.waiting
            text: qsTr("Caps Lock is on")
            weight: 600
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
        T.Button {
            id: help

            anchors.horizontalCenter: parent.horizontalCenter
            visible: form.visible && !root.session.waiting
            implicitWidth: implicitContentWidth + 28
            implicitHeight: implicitContentHeight + 16
            text: qsTr("I forgot my password")
            focusPolicy: Qt.TabFocus
            Accessible.name: text
            Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
            Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
            onClicked: {
                root.session.explainRecovery()
                field.forceActiveFocus()
            }
            background: LockFocusRing {
                shown: help.visualFocus
                radius: 12
            }
            contentItem: LockLabel {
                text: help.text
                weight: 550
                underline: true
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
}
