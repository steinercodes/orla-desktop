import QtQuick
import Orla
import Orla.App
import Orla.Notices
import Orla.Services

// The window of the application: design/Avisos.dc.html.
AppWindow {
    id: root

    readonly property real side: Theme.noticeWindowPadding - Theme.frameSide

    title: qsTr("Notices")
    // Of dados/aplicativos.json.
    preferredSize: Qt.size(560, 580)
    minimumWidth: 360 - 2 * Theme.frameSide
    minimumHeight: 340 - Theme.frameTop - Theme.frameSide
    onActiveChanged: {
        if (active) {
            rows.now = new Date()
        }
    }

    Connections {
        target: NoticeBook
        function onRefused() { message.say(qsTr("The Orla session did not answer")) }
    }
    Connections {
        target: ShellRequests
        function onRefused() { message.say(qsTr("The Orla session did not answer")) }
    }
    Connections {
        target: NoticeTest
        function onFailed() { message.say(qsTr("Nobody receives the notices of this session")) }
    }
    NoticeHead {
        id: head

        x: root.side
        y: Theme.contentLine
        width: root.width - 2 * x
        source: NoticeBook
    }
    NoticeFilters {
        id: filters

        // Two applications, or none of these buttons.
        visible: NoticeBook.groupCount > 1
        x: root.side
        y: head.y + head.height
        width: root.width - 2 * x
    }
    ContentSheet {
        x: root.side
        y: filters.visible ? filters.y + filters.height : filters.y
        width: root.width - 2 * x
        height: foot.y - Theme.noticeFootTop - y
        radius: Theme.noticeSheetRadius

        NoticeRows {
            id: rows

            anchors.fill: parent
            source: NoticeBook
            onSheet: true
            inset: Theme.noticeSheetPadding
            emptyHeight: Theme.noticeEmptyHeight
            waiting: NoticeBook.waiting
            absence: NoticeBook.available ? qsTr("Another program is receiving the notices of this session.")
                : qsTr("The Orla session does not answer. The notices come back together with it.")
            Accessible.role: Accessible.Grouping
            Accessible.name: qsTr("Notices")
            onOpened: notice => NoticeBook.open(notice, root)
            onChosen: (notice, action) => NoticeBook.choose(notice, action, root)
            onKeyboardLeft: reason => head.takeKeyboard(reason)
            onMenuRequested: (notice, point, item) => {
                const at = item.mapToItem(null, point.x, point.y)
                menu.openAt(at.x, at.y, NoticeActions.menu(notice, NoticeBook, () => NoticeBook.open(notice, root)), item,
                    root.activeFocusItem === item && item.visualFocus)
            }
        }
    }
    Item {
        id: foot

        x: root.side + Theme.noticeFootInset
        y: root.height - height - root.side
        width: root.width - 2 * x
        height: test.height

        Button {
            id: test

            width: preferences.x - Theme.noticeFootGap
            text: qsTr("Send a test notice")
            enabled: NoticeBook.available
            onClicked: NoticeTest.send(qsTr("Test notice"), NoticePreferences.quiet
                ? qsTr("It arrived in silence, because Do not disturb is on.") : qsTr("This is how notices arrive on the screen."))
        }
        Button {
            id: preferences

            x: parent.width - width
            text: qsTr("Preferences")
            onClicked: ShellRequests.openSettings("notif", root)
        }
    }
    AppMenu { id: menu }
    AppMessage { id: message }
}
