pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

// A question with its answers, as design/Main.dc.html has it. What it asks for goes between its text and its buttons.
ColumnLayout {
    id: root

    default property alias asked: middle.data
    property string title: ""
    // Beside of the title and the text, for what they are about.
    property Component picture: null
    property string text: ""
    // What helps to decide: a list of { name, value }.
    property var facts: []
    // To compare with another device or to write in it.
    property string code: ""
    // Without it there is only the button that gives up.
    property string confirmation: ""
    property string refusal: qsTr("Cancel")
    property bool danger: false
    // Enter gives up at first, so that nobody accepts it without looking.
    property bool cautious: danger
    // Whether what it asks for is there now. Without it there is no empty place.
    property bool asks: true
    // Another way to answer it, or nothing.
    property string alternative: ""
    // Whether it can be confirmed now.
    property bool ready: true
    readonly property Item firstButton: confirmation !== "" && !cautious ? confirming : canceling

    signal confirmed()
    signal canceled()
    signal diverted()

    function confirm() {
        if (ready && confirmation !== "") {
            confirmed()
        }
    }

    spacing: Theme.dialogSpacing
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) confirm() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) confirm() }

    RowLayout {
        spacing: Theme.dialogPictureGap

        Loader {
            visible: active
            active: root.picture !== null
            sourceComponent: root.picture
        }
        ColumnLayout {
            spacing: Theme.dialogTextGap

            Label {
                Layout.fillWidth: true
                text: root.title
                size: Theme.f3
                weight: 650
                leading: 1.3
                // The name of a file may be one long word.
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                Accessible.role: Accessible.Heading
            }
            Label {
                Layout.fillWidth: true
                visible: root.text !== ""
                text: root.text
                color: Theme.ink2
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            }
        }
    }
    Repeater {
        model: root.facts

        RowLayout {
            id: fact

            required property var modelData

            Layout.fillWidth: true
            Layout.topMargin: -Theme.dialogFactGap
            spacing: Theme.dialogFactSpacing

            Label {
                Layout.alignment: Qt.AlignTop
                Layout.preferredWidth: Theme.dialogFactWidth
                text: fact.modelData.name
                color: Theme.ink3
                wrapMode: Text.Wrap
            }
            Label {
                Layout.fillWidth: true
                text: fact.modelData.value
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            }
        }
    }
    Rectangle {
        Layout.fillWidth: true
        visible: root.code !== ""
        implicitHeight: digits.implicitHeight + 2 * Theme.dialogCodePadding
        radius: Theme.dialogCodeRadius
        color: Theme.fill

        Label {
            id: digits

            x: Theme.dialogCodePadding
            y: Theme.dialogCodePadding
            width: parent.width - 2 * x
            horizontalAlignment: Text.AlignHCenter
            text: root.code
            // The code of some devices is longer than the one of the design. Each digit takes about .72 of the size.
            size: Math.min(Theme.dialogCodeSize, width / Math.max(1, text.length) / .72)
            weight: 650
            letterSpacing: .08
            tabularDigits: true
            // One digit after the other, and not as a big number.
            Accessible.name: root.code.split("").join(" ")
        }
    }
    ColumnLayout {
        id: middle

        visible: root.asks && children.length > 0
        spacing: Theme.dialogSpacing
    }
    Button {
        visible: root.alternative !== ""
        enabled: root.ready
        small: true
        text: root.alternative
        onClicked: root.diverted()
    }
    Row {
        Layout.alignment: Qt.AlignRight
        spacing: Theme.dialogButtonGap

        Button {
            id: canceling

            text: root.refusal
            onClicked: root.canceled()
        }
        Button {
            id: confirming

            visible: root.confirmation !== ""
            text: root.confirmation
            primary: true
            danger: root.danger
            enabled: root.ready
            onClicked: root.confirm()
        }
    }
}
