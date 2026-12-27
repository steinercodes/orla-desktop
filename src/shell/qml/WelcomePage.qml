import QtQuick
import QtQuick.Templates as T
import Orla

// One step of the welcome: what it is about, and what there is to choose. It scrolls when the monitor is too low for it.
FocusScope {
    id: root

    default property alias content: body.data
    required property string title
    required property string note
    // It is the one on the screen.
    property bool here: false
    // How high it may be without scrolling.
    property real room: Infinity
    // The same, for what is below its title.
    readonly property real contentRoom: room - body.y

    // What has the focus from the keyboard may be out of sight.
    function show(item) {
        const top = item.mapToItem(column, 0, 0).y - Theme.cardSpacing
        const bottom = top + item.height + 2 * Theme.cardSpacing
        view.contentY = Math.max(0, Math.min(view.contentHeight - view.height, Math.min(top, Math.max(view.contentY, bottom - view.height))))
    }

    implicitHeight: column.implicitHeight

    Connections {
        target: root.Window.window
        enabled: root.here
        function onActiveFocusItemChanged() {
            const item = root.Window.activeFocusItem
            for (let above = item; above; above = above.parent) {
                if (above === body) {
                    root.show(item)
                }
            }
        }
    }
    HoverHandler { id: hover }
    Flickable {
        id: view

        // The cards and the focus rings have a line around them.
        anchors.fill: parent
        anchors.leftMargin: -leftMargin
        anchors.rightMargin: -rightMargin
        anchors.bottomMargin: -bottomMargin
        leftMargin: Theme.launcherCaptionPadding
        rightMargin: Theme.launcherCaptionPadding
        bottomMargin: Theme.launcherCaptionPadding
        contentWidth: column.width
        contentHeight: column.implicitHeight
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height - bottomMargin
        clip: interactive

        T.ScrollBar.vertical: ScrollBar { near: hover.hovered }

        Column {
            id: column

            width: root.width

            Label {
                width: parent.width
                text: root.title
                size: Theme.f5
                weight: 700
                letterSpacing: -.025
                leading: 1.2
                wrapMode: Text.Wrap
                Accessible.role: Accessible.Heading
            }
            Item { width: 1; height: Theme.pageTitleSpacing }
            Label {
                width: parent.width
                text: root.note
                size: Theme.f3
                color: Theme.ink2
                wrapMode: Text.Wrap
            }
            Item { width: 1; height: Theme.welcomeHeadGap }
            Column {
                id: body

                width: parent.width
                spacing: Theme.pageSpacing
            }
        }
    }
}
