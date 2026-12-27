import QtQuick

// Last resort of our own, used when the designed screen cannot be loaded. It only needs QtQuick.
Rectangle {
    id: root

    required property LockSession session

    color: "#0f3038"

    Component.onCompleted: session.open()

    Column {
        anchors.centerIn: parent
        width: Math.min(420, root.width - 40)
        spacing: 16

        Text {
            width: parent.width
            text: qsTr("Session locked")
            color: "#ffffff"
            font.pixelSize: 26
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            width: parent.width
            text: root.session.status
            textFormat: Text.PlainText
            color: "#ffffff"
            font.pixelSize: 16
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
        }
        Rectangle {
            width: parent.width
            height: 48
            color: "transparent"
            border.color: "#ffffff"
            border.width: 2

            TextInput {
                anchors.fill: parent
                anchors.margins: 12
                focus: true
                enabled: root.session.canAnswer
                color: "#ffffff"
                font.pixelSize: 18
                clip: true
                echoMode: root.session.secret ? TextInput.Password : TextInput.Normal
                inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                text: root.session.draft
                Accessible.name: root.session.status
                onTextEdited: root.session.draft = text
                onAccepted: root.session.submit()
                onEnabledChanged: if (enabled) forceActiveFocus()
                // As in the other one: nothing goes to the session from here, nor comes from it.
                selectByMouse: false
                Keys.onPressed: event => event.accepted = [StandardKey.Copy, StandardKey.Cut, StandardKey.Paste].some(key => event.matches(key))

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.MiddleButton
                }
            }
        }
    }
}
