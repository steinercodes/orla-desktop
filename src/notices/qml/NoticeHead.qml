import QtQuick
import Orla
import Orla.Services

// How many of the notices are new, and what can be done with all of them: the first line of design/Avisos.dc.html.
Item {
    id: root

    required property NoticeSource source

    function takeKeyboard(reason) {
        quiet.forceActiveFocus(reason)
    }

    implicitHeight: Theme.noticeHeaderTop + Theme.iconButtonSize + Theme.noticeHeaderBottom

    Label {
        x: Theme.noticeHeaderStart
        y: Theme.noticeHeaderTop + Math.round((Theme.iconButtonSize - height) / 2)
        width: tools.x - Theme.noticeHeaderGap - x
        text: NoticeNames.fresh(root.source.unread)
        size: Theme.f3
        weight: 650
        elide: Text.ElideRight
        Accessible.role: Accessible.Heading
    }
    Row {
        id: tools

        x: parent.width - width - Theme.noticeHeaderEnd
        y: Theme.noticeHeaderTop
        spacing: Theme.noticeHeaderGap

        IconButton {
            id: quiet

            symbol: "bellOff"
            text: qsTr("Do not disturb")
            checked: NoticePreferences.quiet
            Accessible.checkable: true
            // The button writes over it when an assistive program starts.
            Accessible.onCheckableChanged: Accessible.checkable = true
            onClicked: NoticePreferences.quiet = !NoticePreferences.quiet
        }
        IconButton {
            symbol: "check"
            text: qsTr("Mark all as read")
            enabled: root.source.count > 0
            onClicked: root.source.readAll()
        }
        IconButton {
            symbol: "trash"
            text: qsTr("Clear the notices")
            enabled: root.source.count > 0
            onClicked: {
                root.takeKeyboard(visualFocus ? Qt.TabFocusReason : Qt.OtherFocusReason)
                root.source.clear()
            }
        }
    }
}
