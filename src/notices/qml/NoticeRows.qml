pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Services

// The notices themselves, those of today and those of before, or what there is to say when there are none:
// design/Avisos.dc.html.
FocusScope {
    id: root

    required property NoticeSource source
    // On the sheet of a window, or in a panel.
    property bool onSheet: false
    // Around them, and it moves with them.
    property real inset: 0
    // Of what is said instead of them.
    property real emptyHeight: height
    // For how long ago they came. It stands still while nobody looks.
    property date now: new Date()
    // Nothing is known about them yet.
    property bool waiting: false
    // Why there cannot be any.
    property string absence: qsTr("Another program is receiving the notices of this session.")
    readonly property alias contentHeight: scroll.contentHeight
    // A panel that is closed has no rows, so that many notices cost nothing then.
    readonly property bool shown: visible && Window.visibility !== Window.Hidden
    readonly property color faintInk: onSheet ? Theme.ink3 : Theme.frameInk3

    signal opened(notice: notice)
    signal chosen(notice: notice, action: string)
    signal menuRequested(notice: notice, point: point, item: Item)
    // The one that had the keyboard was the last one.
    signal keyboardLeft(reason: int)

    function reset() {
        now = new Date()
        scroll.contentY = 0
    }
    function rowAt(place) {
        return (rows.itemAt(place) as NoticePlace)?.row ?? null
    }
    // Keeps what has the focus in sight.
    function reveal(item) {
        if (!item || !item.visible || scroll.contentHeight <= scroll.height) {
            return
        }
        const top = item.mapToItem(scroll.contentItem, 0, 0).y
        if (top < scroll.contentY) {
            scroll.contentY = Math.max(0, top - Theme.noticeRowSpacing)
        } else if (top + item.height > scroll.contentY + scroll.height) {
            scroll.contentY = Math.min(scroll.contentHeight - scroll.height, top + item.height - scroll.height)
        }
    }
    function moveKeyboard(place, reason = Qt.TabFocusReason) {
        rowAt(Math.max(0, Math.min(place, rows.count - 1)))?.takeKeyboard(reason)
    }
    // The keyboard stays in the list when the one that has it leaves, for any reason.
    function follow(place, row) {
        // While another window is in use, this one gets the keyboard back later, and remembers whether the focus came from
        // it: see FocusKeeper.
        const has = Window.active ? row?.activeFocus : root.focus && row?.focus
        if (!has) {
            return
        }
        const reason = !Window.active ? Qt.ActiveWindowFocusReason
            : (Window.activeFocusItem as T.Control)?.visualFocus ? Qt.TabFocusReason : Qt.OtherFocusReason
        if (rows.count > 0) {
            moveKeyboard(place, reason)
        } else {
            keyboardLeft(reason)
        }
    }

    // One of them, with what comes before and after it.
    component NoticePlace: TextColumn {
        property NoticeRow row: null
        property bool old: false
    }

    Window.onActiveFocusItemChanged: {
        const item = Window.activeFocusItem
        for (let parent = item; parent; parent = parent.parent) {
            if (parent === scroll.contentItem) {
                reveal(item)
                return
            }
        }
    }

    Timer {
        interval: 30000
        repeat: true
        running: root.shown
        onTriggered: root.now = new Date()
    }
    Flickable {
        id: scroll

        anchors.fill: parent
        visible: rows.count > 0
        clip: contentHeight > height
        interactive: contentHeight > height
        boundsBehavior: Flickable.StopAtBounds
        contentHeight: column.implicitHeight + 2 * root.inset
        ScrollBar.vertical: ScrollBar { near: hover.hovered }

        HoverHandler { id: hover }
        TextColumn {
            id: column

            x: root.inset
            y: root.inset
            width: parent.width - 2 * x

            Repeater {
                id: rows

                model: root.shown ? root.source.all : null
                onItemRemoved: (index, item) => root.follow(index, (item as NoticePlace)?.row ?? null)

                NoticePlace {
                    id: place

                    required property notice entry
                    required property int index
                    old: Qt.formatDate(entry.at, "yyyy-MM-dd") !== Qt.formatDate(root.now, "yyyy-MM-dd")
                    // The first one of today, or of before.
                    readonly property bool begins: index === 0 || (rows.itemAt(index - 1) as NoticePlace)?.old !== old

                    width: column.width
                    row: noticeRow

                    Item {
                        readonly property real exactHeight: caption.exactHeight + Theme.noticeCaptionTop + Theme.noticeCaptionBottom

                        visible: place.begins
                        width: parent.width
                        height: Math.round(exactHeight)

                        Label {
                            id: caption

                            x: Theme.noticeRowPadding
                            y: Theme.noticeCaptionTop
                            text: place.old ? qsTr("Before") : qsTr("Today")
                            size: Theme.f0
                            weight: 600
                            color: root.faintInk
                            Accessible.role: Accessible.Heading
                        }
                    }
                    NoticeRow {
                        id: noticeRow

                        width: parent.width
                        entry: place.entry
                        onSheet: root.onSheet
                        ago: NoticeNames.ago(place.entry.at, root.now)
                        onOpened: root.opened(place.entry)
                        onChosen: action => root.chosen(place.entry, action)
                        onRemoved: root.source.remove(place.entry.id)
                        onMenuRequested: (point, item) => root.menuRequested(place.entry, point, item)
                        Keys.onUpPressed: root.moveKeyboard(place.index - 1)
                        Keys.onDownPressed: root.moveKeyboard(place.index + 1)
                        Keys.onPressed: event => {
                            if (event.key === Qt.Key_Home || event.key === Qt.Key_End) {
                                root.moveKeyboard(event.key === Qt.Key_Home ? 0 : rows.count - 1)
                                event.accepted = true
                            }
                        }
                    }
                    Item {
                        width: 1
                        height: Theme.noticeRowSpacing
                    }
                }
            }
        }
    }
    Column {
        visible: root.source.count === 0 && !root.waiting
        y: root.inset + (Math.min(root.emptyHeight, root.height - 2 * root.inset) - height) / 2
        x: root.inset + Theme.emptyPadding
        width: parent.width - 2 * x
        spacing: Theme.emptySpacing

        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: root.source.serving ? qsTr("All caught up") : qsTr("Notices unavailable")
            size: Theme.f3
            weight: 600
        }
        Label {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            color: root.faintInk
            text: !root.source.serving ? root.absence
                : NoticePreferences.quiet ? qsTr("Do not disturb is on.") : qsTr("When something happens, it appears here.")
        }
    }
}
