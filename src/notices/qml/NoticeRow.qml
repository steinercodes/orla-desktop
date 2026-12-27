import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Services

// A notice in the list: the row of design/Avisos.dc.html.
FocusScope {
    id: root

    required property notice entry
    // How long ago it came.
    required property string ago
    // On the sheet of a window, or in a panel.
    property bool onSheet: false

    signal opened()
    signal removed()
    signal chosen(action: string)
    signal menuRequested(point: point, item: Item)

    function takeKeyboard(reason) {
        whole.forceActiveFocus(reason)
    }

    // For TextColumn.
    property real offset: 0
    readonly property real exactHeight: Math.max(words.exactHeight, Theme.noticeRowIconSize) + 2 * Theme.noticeRowPadding

    implicitHeight: Math.round(offset + exactHeight)
    Accessible.role: Accessible.ListItem
    Accessible.name: [NoticeNames.spoken(entry), ago].join(". ")
    Accessible.description: entry.read ? "" : qsTr("Not read")

    Rectangle {
        anchors.fill: parent
        radius: Theme.noticeRowRadius
        color: root.entry.read ? "transparent" : root.onSheet ? Theme.selection : Theme.fill
    }
    T.AbstractButton {
        id: whole

        anchors.fill: parent
        focus: true
        focusPolicy: Qt.StrongFocus
        hoverEnabled: true
        text: qsTr("Open")
        Accessible.name: qsTr("Open %1").arg(root.entry.title)
        onClicked: root.opened()
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onDeletePressed: root.removed()
        Keys.onMenuPressed: root.menuRequested(Qt.point(Theme.noticeRowPadding, Theme.noticeRowPadding + Theme.noticeRowIconSize), whole)
        background: Item {
            FocusRing {
                byKeyboard: whole.visualFocus
                focused: whole.activeFocus
                inset: true
                controlRadius: Theme.noticeRowRadius
            }
        }

        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: eventPoint => root.menuRequested(eventPoint.position, whole)
        }
    }
    NoticeIcon {
        x: Theme.noticeRowPadding
        y: Theme.noticeRowPadding
        entry: root.entry
        iconSize: Theme.noticeRowIconSize
    }
    TextColumn {
        id: words

        offset: root.offset
        x: Theme.noticeRowPadding + Theme.noticeRowIconSize + Theme.noticeGap
        y: Theme.noticeRowPadding
        width: remove.x - Theme.noticeRowGap - x

        Item {
            readonly property real exactHeight: title.exactHeight

            width: parent.width
            height: title.height

            Label {
                id: title

                width: parent.width - time.width - Theme.noticeTimeGap
                text: root.entry.title
                weight: root.entry.read ? 500 : 700
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                id: time

                x: parent.width - width
                y: title.baselineOffset - baselineOffset
                text: root.ago
                size: Theme.f0
                color: !root.onSheet ? Theme.frameInk3 : root.entry.read ? Theme.ink3 : Theme.ink2
                Accessible.ignored: true
            }
        }
        Item {
            width: 1
            height: 1
        }
        Label {
            visible: text !== ""
            width: parent.width
            text: root.entry.body
            color: Theme.ink2
            leading: Theme.noticeLeading
            wrapMode: Text.Wrap
            Accessible.ignored: true
        }
        NoticeButtons {
            width: parent.width
            topPadding: Theme.noticeTimeGap
            actions: root.entry.actions
            onChosen: action => root.chosen(action)
        }
    }
    IconButton {
        id: remove

        x: parent.width - width - Theme.noticeRowPadding
        y: Theme.noticeRowPadding
        implicitWidth: Theme.noticeCloseSize
        implicitHeight: Theme.noticeCloseSize
        symbol: "x"
        symbolSize: Theme.smallIconSize
        text: qsTr("Remove %1").arg(root.entry.title)
        onClicked: root.removed()
    }
}
