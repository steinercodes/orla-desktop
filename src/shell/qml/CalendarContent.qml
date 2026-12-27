import QtQuick
import Orla
import Orla.Notices
import Orla.Services

// "Calendário e avisos" of design/Main.dc.html.
FocusScope {
    id: root

    property int firstDay: 0
    // For how long ago the notices came.
    property alias now: notices.now
    property real maximumWidth: Theme.calendarWidth
    property real maximumHeight: 100000
    readonly property real innerWidth: width - 2 * Theme.panelPadding

    signal calendarRequested(day: string)
    signal opened(notice: notice)
    signal chosen(notice: notice, action: string)
    signal menuRequested(notice: notice, point: point, item: Item)

    function reset() {
        month.reset()
        notices.reset()
        scroll.contentY = 0
        // Tab begins at the first control again.
        scroll.focus = true
    }

    implicitWidth: Math.min(Theme.calendarWidth, maximumWidth)
    implicitHeight: Math.min(Math.round(scroll.contentHeight), maximumHeight)
    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Calendar and notices")

    // A click between two controls does not close it.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
    }
    Glass {
        anchors.fill: parent
        radius: Theme.panelRadius
        density: Theme.panelDensity
    }
    Flickable {
        id: scroll

        anchors.fill: parent
        focus: true
        clip: contentHeight > height
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        contentHeight: Math.max(month.exactHeight, Theme.calendarHeight) + 2 * Theme.panelPadding
        ScrollBar.vertical: ScrollBar { near: hover.hovered }

        HoverHandler { id: hover }
        MonthView {
            id: month

            x: Theme.panelPadding
            y: Theme.panelPadding
            // Both grow by the same.
            width: Math.round((root.innerWidth - Theme.calendarGap + Theme.calendarMonthWidth - Theme.calendarNoticesWidth) / 2)
            height: implicitHeight
            firstDay: root.firstDay
            onOpened: day => root.calendarRequested(day)
        }
        NoticeList {
            id: notices

            source: Notices
            x: month.x + month.width + Theme.calendarGap
            y: Theme.panelPadding
            width: root.width - Theme.panelPadding - x
            height: scroll.contentHeight - 2 * Theme.panelPadding
            onOpened: notice => root.opened(notice)
            onChosen: (notice, action) => root.chosen(notice, action)
            onMenuRequested: (notice, point, item) => root.menuRequested(notice, point, item)
        }
    }
}
