import QtQuick
import Orla
import ".."

// .lkp in design/orla-kit.css.
FocusScope {
    id: root

    required property LockSession session
    required property Item blurredBackdrop
    property bool revealed: false
    property bool capsLock: false
    readonly property int textSize: Math.round(16 * Theme.textFactor)
    readonly property string hint: session.secret ? qsTr("Password") : qsTr("Answer")

    implicitHeight: Theme.lockControlHeight
    // Qt gives no name to a password field itself, only its description.
    Accessible.role: Accessible.Grouping
    Accessible.name: hint

    // Shown again only by a new decision.
    onVisibleChanged: revealed = false
    Connections {
        target: root.session

        function onAskingChanged() { root.revealed = false }
        function onCanAnswerChanged() {
            if (root.session.canAnswer && root.activeFocus) {
                input.forceActiveFocus()
            }
        }
    }

    GlassSurface {
        anchors.fill: parent
        blurredBackdrop: root.blurredBackdrop
        radius: height / 2
        shadow: false
    }
    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: "transparent"
        border.width: root.session.rejected || input.activeFocus ? 2 : 1.5
        border.color: root.session.rejected ? Theme.lockWrong : input.activeFocus ? Theme.lockInk : Qt.alpha(Theme.lockInk, .5)
    }
    TextInput {
        id: input

        anchors.left: parent.left
        anchors.leftMargin: 20
        anchors.right: peek.visible ? peek.left : parent.right
        anchors.rightMargin: peek.visible ? 0 : 20
        anchors.verticalCenter: parent.verticalCenter
        focus: true
        activeFocusOnTab: true
        // Read only instead of disabled, so that the keyboard stays here while the answer is checked.
        readOnly: !root.session.canAnswer
        opacity: readOnly ? .55 : 1
        clip: true
        color: Theme.lockInk
        selectionColor: Qt.alpha(Theme.lockInk, .35)
        selectedTextColor: Theme.lockInk
        font.family: Theme.fontFamily
        font.pixelSize: root.textSize
        font.letterSpacing: echoMode === TextInput.Password && text !== "" ? .12 * root.textSize : 0
        echoMode: root.session.secret && !root.revealed ? TextInput.Password : TextInput.Normal
        inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
        // Selected text would reach the clipboard of the session.
        selectByMouse: false
        text: root.session.draft
        Accessible.role: Accessible.EditableText
        Accessible.name: root.hint
        Accessible.description: root.session.status

        onTextEdited: root.session.draft = text
        onAccepted: root.session.submit()
        Keys.onPressed: event => {
            root.watchCapsLock(event)
            // What was copied in the session is not for who is here, and with the eye they would read it. And Qt would type
            // the letter of a shortcut of the session, which does not work here.
            event.accepted = [StandardKey.Copy, StandardKey.Cut, StandardKey.Paste].some(key => event.matches(key))
                || Boolean(event.modifiers & Qt.MetaModifier)
        }

        // It would paste what is selected in the session.
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.MiddleButton
        }
    }
    LockLabel {
        anchors.left: input.left
        anchors.verticalCenter: parent.verticalCenter
        visible: input.text === "" && input.preeditText === ""
        text: root.hint
        size: root.textSize
        opacity: Theme.highContrast ? 1 : .82
        Accessible.ignored: true
    }
    RoundButton {
        id: peek

        anchors.right: parent.right
        anchors.rightMargin: 5
        anchors.verticalCenter: parent.verticalCenter
        diameter: 38
        visible: root.session.secret
        symbol: root.revealed ? "eyeOff" : "eye"
        text: root.revealed ? qsTr("Hide the password") : qsTr("Show the password")
        onClicked: root.revealed = !root.revealed
    }

    // Qt has no state for this key, so it is deduced from what a letter becomes.
    function watchCapsLock(event) {
        if (event.key === Qt.Key_CapsLock) {
            capsLock = !capsLock
        } else if (event.text.length === 1 && event.text.toLowerCase() !== event.text.toUpperCase()
                   && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
            capsLock = (event.text === event.text.toUpperCase()) !== Boolean(event.modifiers & Qt.ShiftModifier)
        }
    }
}
