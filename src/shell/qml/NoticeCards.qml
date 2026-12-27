pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services
import Orla.Shell

// The notices that just arrived, in a corner of the monitor.
Item {
    id: root

    required property screenLayout metrics
    // Of the monitor.
    required property int screenWidth
    // toastR and toastB of design/Main.dc.html: beside the dock when it leaves room for them, or over it.
    readonly property bool overDock: metrics.dockPosition === "bottom" && !metrics.dockHides
        && (metrics.dockStyle !== "float" || metrics.joined || metrics.dockAlignment === "end" || screenWidth < Theme.noticeRoomWidth)
    readonly property int bar: metrics.barPosition === "bottom" ? metrics.barHeight : 0
    readonly property int side: (metrics.dockPosition === "right" ? metrics.insetRight : 0) + Theme.noticeMargin
    readonly property int below: bar + (overDock ? metrics.insetBottom - bar + Theme.noticeMargin : Theme.noticeEdgeMargin)
    readonly property list<rect> areas: {
        const areas = []
        for (let i = 0; i < cards.count; ++i) {
            const card = cards.itemAt(i)
            if (card) {
                areas.push(Qt.rect(column.x, column.y + card.y, card.width, card.height))
            }
        }
        return areas
    }

    signal opened(notice: notice)
    signal chosen(notice: notice, action: string)

    implicitWidth: Theme.noticeWidth + side
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Notices")

    Connections {
        target: Notices
        function onAppeared(notice) {
            root.Accessible.announce(NoticeNames.spoken(notice), notice.urgent ? Accessible.Assertive : Accessible.Polite)
        }
    }
    TextColumn {
        id: column

        readonly property real exactY: root.height - root.below - exactHeight

        x: root.width - width - root.side
        y: Math.round(exactY)
        offset: exactY - y
        width: Theme.noticeWidth
        height: implicitHeight
        spacing: Theme.noticeSpacing

        HoverHandler { onHoveredChanged: Notices.held = hovered }
        Repeater {
            id: cards

            model: Notices.cards

            NoticeCard {
                required property int index

                // The shadow of an older one falls on the next.
                z: -index
                onOpened: root.opened(entry)
                onDismissed: Notices.dismiss(entry.id)
                onChosen: action => root.chosen(entry, action)
            }
        }
    }
}
