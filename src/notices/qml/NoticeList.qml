import QtQuick
import Orla.Services

// The notices that the person did not remove, as design/Avisos.dc.html has them in a panel.
FocusScope {
    id: root

    required property NoticeSource source
    property alias now: rows.now

    signal opened(notice: notice)
    signal chosen(notice: notice, action: string)
    signal menuRequested(notice: notice, point: point, item: Item)

    function reset() {
        rows.reset()
    }

    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Notices")

    NoticeHead {
        id: head

        width: parent.width
        source: root.source
    }
    NoticeRows {
        id: rows

        y: head.height
        width: parent.width
        height: parent.height - y
        source: root.source
        onOpened: notice => root.opened(notice)
        onChosen: (notice, action) => root.chosen(notice, action)
        onMenuRequested: (notice, point, item) => root.menuRequested(notice, point, item)
        onKeyboardLeft: reason => head.takeKeyboard(reason)
    }
}
