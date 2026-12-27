pragma ComponentBehavior: Bound
import QtQuick

// .inp in design/orla-kit.css, with .find when it has a symbol, and the message under a wrong value of its dialogs.
FocusScope {
    id: root

    property alias text: input.text
    property alias readOnly: input.readOnly
    property alias maximumLength: input.maximumLength
    property alias selectedText: input.selectedText
    // The name for assistive programs. The placeholder is only an example of what to write.
    property string label: placeholder
    property string placeholder: ""
    property string symbol: ""
    property string error: ""
    // The field lies on the frame or on a panel, not on the content sheet.
    property bool overFrame: false
    // A password: only dots, unless the person asks to see it.
    property bool secret: false
    property bool revealed: false
    // It only takes digits.
    property bool digits: false
    // The one of the menu of applications.
    property bool large: false
    // In the place of a short name: its text is in the middle.
    property bool small: false

    readonly property int fieldHeight: large ? Theme.launcherFieldHeight : small ? Theme.overviewNameHeight : Theme.controlHeight
    readonly property int fieldRadius: large ? Theme.launcherFieldRadius : Theme.buttonRadius
    readonly property real textSize: large ? Theme.f3 : Theme.f2

    signal accepted()
    signal edited()

    function selectAll() { input.selectAll() }
    function select(from, to) { input.select(from, to) }
    function clear() {
        input.clear()
        input.focus = true
        revealed = false
    }

    implicitWidth: 200
    implicitHeight: fieldHeight + (message.visible ? Theme.fieldMessageGap + message.implicitHeight : 0)
    activeFocusOnTab: false
    onErrorChanged: {
        if (error !== "") {
            input.Accessible.announce(error, Accessible.Assertive)
        }
    }

    Rectangle {
        id: frame

        width: parent.width
        height: root.fieldHeight
        radius: root.fieldRadius
        opacity: root.enabled ? 1 : Theme.disabledOpacity
        layer.enabled: !root.enabled
        color: input.activeFocus || root.small ? Theme.raised : Theme.fill

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }

        InnerLine {
            border.width: input.activeFocus ? Theme.fieldFocusWidth : 1
            border.color: input.activeFocus ? Theme.accent : Theme.controlLine
        }
        FocusRing {
            focused: input.activeFocus
            controlRadius: root.fieldRadius
        }
        // The margins focus the field too, with the cursor at the end that is nearer.
        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.IBeamCursor
            onPressed: mouse => {
                input.forceActiveFocus(Qt.MouseFocusReason)
                input.cursorPosition = mouse.x < input.x ? 0 : input.length
            }
        }
        Icon {
            x: root.large ? Theme.launcherFieldIconOffset : Theme.searchIconOffset
            anchors.verticalCenter: parent.verticalCenter
            visible: root.symbol !== ""
            name: root.symbol
            iconSize: root.large ? Theme.iconSize : Theme.smallIconSize
            iconColor: hint.color
        }
        Label {
            id: hint

            x: input.x
            width: input.roomWidth
            height: parent.height
            visible: input.length === 0 && input.preeditText === ""
            text: root.placeholder
            size: root.textSize
            color: root.overFrame && !input.activeFocus ? Theme.frameInk3 : Theme.ink3
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        RegularExpressionValidator {
            id: onlyDigits

            regularExpression: /[0-9]*/
        }
        TextLine {
            id: input

            x: root.small ? Theme.overviewNameRadius : root.symbol === "" ? Theme.fieldPadding : root.large ? Theme.launcherFieldPadding : Theme.searchPadding
            roomWidth: parent.width - x - (root.small ? x : root.secret ? eye.width : Theme.fieldPadding)
            roomHeight: parent.height
            size: root.textSize
            focus: true
            horizontalAlignment: root.small ? TextInput.AlignHCenter : TextInput.AlignLeft
            echoMode: root.secret && !root.revealed ? TextInput.Password : TextInput.Normal
            inputMethodHints: root.secret ? Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhHiddenText
                : root.digits ? Qt.ImhDigitsOnly : Qt.ImhNone
            validator: root.digits ? onlyDigits : null
            Accessible.name: root.label
            // Qt does not tell the name of a field that hides what is written.
            Accessible.description: [echoMode === TextInput.Password ? root.label : "", root.error].filter(Boolean).join(". ")

            onAccepted: root.accepted()
            onTextEdited: root.edited()
        }
    }
    // As the one of the lock screen in design/Bloqueio.dc.html.
    IconButton {
        id: eye

        visible: root.secret
        x: parent.width - width
        implicitWidth: Theme.controlHeight
        implicitHeight: Theme.controlHeight
        // The pointer does not take the cursor out of the text.
        focusPolicy: Qt.TabFocus
        symbol: root.revealed ? "eyeOff" : "eye"
        symbolSize: Theme.iconSize
        text: root.revealed ? qsTr("Hide what is written") : qsTr("Show what is written")
        onClicked: root.revealed = !root.revealed
    }
    Label {
        id: message

        y: root.fieldHeight + Theme.fieldMessageGap
        width: parent.width
        visible: root.error !== ""
        text: root.error
        size: Theme.f1
        color: Theme.danger
        wrapMode: Text.Wrap
        Accessible.role: Accessible.AlertMessage
    }
}
