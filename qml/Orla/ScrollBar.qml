import QtQuick
import QtQuick.Templates as T

// .scroll in design/orla-kit.css: thin, over the content, and only while it is of use.
T.ScrollBar {
    id: root

    // The pointer is over what it scrolls.
    property bool near: false

    implicitWidth: Theme.scrollBarRoom
    implicitHeight: Theme.scrollBarRoom
    minimumSize: Math.min(1, Theme.scrollBarMinimumLength / Math.max(1, vertical ? height : width))
    visible: size < 1
    hoverEnabled: true
    opacity: near || active || hovered || pressed ? 1 : 0
    Accessible.ignored: true

    Behavior on opacity {
        enabled: Theme.motionEnabled
        NumberAnimation { duration: Theme.quickDuration }
    }

    contentItem: Item {
        Rectangle {
            x: root.vertical ? parent.width - width - Theme.scrollBarMargin : 0
            y: root.vertical ? 0 : parent.height - height - Theme.scrollBarMargin
            width: root.vertical ? Theme.scrollBarWidth : parent.width
            height: root.vertical ? parent.height : Theme.scrollBarWidth
            radius: Theme.scrollBarWidth / 2
            color: root.hovered || root.pressed ? Theme.ink3 : Theme.line2
        }
    }
}
