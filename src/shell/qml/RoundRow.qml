import QtQuick
import QtQuick.Templates as T
import Orla

// Two lines beside a round symbol, or without one: what the tiles and the rows of the quick panel share.
T.AbstractButton {
    id: root

    property string symbol: ""
    // In the place of the symbol, and as large.
    property Component picture: null
    property string note: ""
    property bool on: false
    // Whether a click does something.
    property bool acts: true
    property real titleLeading: 1.25
    property real noteSize: Theme.f0
    property real noteLeading: Theme.pageLeading
    property int radius: Theme.quickTileRadius

    implicitWidth: contentItem.implicitWidth + leftPadding + rightPadding
    implicitHeight: contentItem.implicitHeight + topPadding + bottomPadding
    hoverEnabled: true
    // It does not lose the focus that it has when its service goes away.
    focusPolicy: acts || activeFocus ? Qt.StrongFocus : Qt.NoFocus
    Accessible.role: !acts ? Accessible.StaticText : checkable ? Accessible.CheckBox : Accessible.Button
    // Qt leaves this behind when a text becomes something to press, as when its service answers.
    Accessible.readOnly: !acts
    Accessible.name: text
    Accessible.description: note
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
    // A click changes it before its service does.
    onClicked: {
        if (checkable) {
            checked = Qt.binding(() => root.on)
        }
    }

    background: Item {
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            inset: true
            controlRadius: root.radius
        }
    }
    contentItem: Item {
        implicitWidth: words.x + Math.max(title.implicitWidth, remark.implicitWidth)
        implicitHeight: Math.max(round.visible || root.picture !== null ? round.height : 0, words.height)

        RoundSymbol {
            id: round

            visible: root.symbol !== "" && root.picture === null
            anchors.verticalCenter: parent.verticalCenter
            symbol: root.symbol
            on: root.on
        }
        Loader {
            active: root.picture !== null
            anchors.verticalCenter: parent.verticalCenter
            width: round.width
            height: round.height
            sourceComponent: root.picture
        }
        Column {
            id: words

            x: round.visible || root.picture !== null ? round.width + Theme.quickTileGap : 0
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - x

            Label {
                id: title

                width: parent.width
                text: root.text
                weight: 600
                leading: root.titleLeading
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                id: remark

                visible: text !== ""
                width: parent.width
                text: root.note
                size: root.noteSize
                leading: root.noteLeading
                color: Theme.ink2
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }
}
