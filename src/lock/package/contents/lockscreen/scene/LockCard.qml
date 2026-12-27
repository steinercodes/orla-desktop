import QtQuick
import QtQuick.Templates as T
import Orla

// .lkc in design/orla-kit.css: something that the session tells. Only shows what it receives, because what the person
// hides does not even reach the lock screen.
Item {
    id: root

    property string title: ""
    property string body: ""
    property string moment: ""
    // One of these: an icon of Orla, a picture of the image provider or a symbol. Without any there is no place for it.
    property string own: ""
    property string picture: ""
    property string symbol: ""
    // It leads somewhere.
    property bool acts: false
    // Buttons at its end.
    property alias controls: trailing.data
    required property Item blurredBackdrop
    readonly property bool marked: own !== "" || picture !== "" || symbol !== ""

    signal chosen()

    // Both lines together, because each one alone is a whole number of pixels, and with less around what has buttons.
    readonly property int lines: Math.round((body === "" ? 1 : 2) * Theme.f2 * Theme.pageLeading)

    implicitHeight: Math.max(marked ? Theme.lockCardIcon + 24 : 0, lines + (trailing.width > 0 ? 16 : 24), trailing.height + 16)
    Accessible.role: acts ? Accessible.Grouping : Accessible.StaticText
    Accessible.name: [title, body, moment].filter(Boolean).join(", ")
    Accessible.ignored: acts

    GlassSurface {
        anchors.fill: parent
        blurredBackdrop: root.blurredBackdrop
        radius: Theme.lockCardRadius
        tint: button.hovered || button.down ? Theme.lockLitGlass : Theme.lockGlass
    }
    Item {
        id: mark

        x: 14
        width: root.marked ? Theme.lockCardIcon : 0
        height: Theme.lockCardIcon
        anchors.verticalCenter: parent.verticalCenter

        AppIcon {
            anchors.fill: parent
            visible: root.own !== ""
            name: root.own
            iconSize: Theme.lockCardIcon
        }
        Image {
            anchors.fill: parent
            source: root.picture === "" ? "" : "image://orla-lock/" + root.picture
            smooth: true
            mipmap: true
        }
        Rectangle {
            anchors.fill: parent
            visible: root.symbol !== ""
            radius: width / 2
            color: Qt.alpha(Theme.lockInk, .16)

            Icon {
                anchors.centerIn: parent
                name: root.symbol
                iconColor: Theme.lockInk
            }
        }
    }
    Column {
        id: words

        anchors.left: mark.right
        anchors.leftMargin: root.marked ? 12 : 0
        anchors.right: trailing.left
        anchors.rightMargin: trailing.width > 0 ? 12 : 14
        anchors.verticalCenter: parent.verticalCenter

        Item {
            width: parent.width
            height: heading.height

            LockLabel {
                id: heading

                anchors.left: parent.left
                anchors.right: when.left
                anchors.rightMargin: when.text ? 10 : 0
                text: root.title
                weight: 650
                elide: Text.ElideRight
            }
            LockLabel {
                id: when

                anchors.right: parent.right
                text: root.moment
                size: Theme.f0
                opacity: Theme.highContrast ? 1 : .85
            }
        }
        LockLabel {
            width: parent.width
            visible: text !== ""
            text: root.body
            opacity: Theme.highContrast ? 1 : .92
            elide: Text.ElideRight
        }
    }
    Row {
        id: trailing

        anchors.right: parent.right
        anchors.rightMargin: width > 0 ? 8 : 0
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12
    }
    T.AbstractButton {
        id: button

        anchors.fill: parent
        visible: root.acts
        hoverEnabled: true
        focusPolicy: Qt.TabFocus
        text: root.Accessible.name
        Accessible.name: text
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
        onClicked: root.chosen()

        LockFocusRing {
            shown: button.visualFocus
            radius: Theme.lockCardRadius + 5
        }
    }
}
