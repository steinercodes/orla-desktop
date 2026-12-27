import QtQuick
import Orla
import Orla.Notices
import Orla.Services
import Orla.Settings
import Orla.Shell

// The calendar and the notices, which the time opens.
PanelWindow {
    id: root

    required property MenuWindow menu

    signal noticeOpened(notice: notice, from: Window)
    signal noticeChosen(notice: notice, action: string, from: Window)

    function toggle(surface, place, item) {
        if (visible && owner === surface) {
            close()
            return
        }
        content.reset()
        openAt(surface, place, item)
    }

    title: qsTr("Calendar and notices")
    panel: content
    // Its own menu is over it.
    stays: menu.visible && menu.owner === root

    CalendarContent {
        id: content

        width: implicitWidth
        height: implicitHeight
        maximumWidth: root.roomWidth
        maximumHeight: root.roomHeight
        focus: true
        firstDay: Desktop.weekStart
        onCalendarRequested: day => {
            const from = root.owner
            root.choose(() => Shell.openCalendar(day, from))
        }
        onOpened: notice => {
            const from = root.owner
            root.choose(() => root.noticeOpened(notice, from))
        }
        onChosen: (notice, action) => {
            const from = root.owner
            root.choose(() => root.noticeChosen(notice, action, from))
        }
        onMenuRequested: (notice, point, item) => {
            const at = item.mapToItem(null, point.x, point.y)
            root.menu.openAt(root, { x: at.x, y: at.y }, NoticeActions.menu(notice, Notices, () => content.opened(notice)), "notice", item)
        }
        Keys.onEscapePressed: root.close()
    }
}
