import QtQuick
import Orla
import Orla.Settings
import Orla.Switcher

// KWin draws its own windows without the help of a shell, so this one has only what it needs.
Window {
    id: root

    required property rect monitor
    required property var windows
    required property int currentIndex

    signal chosen(index: int)

    x: Math.round(monitor.x + (monitor.width - width) / 2)
    y: Math.round(monitor.y + monitor.height * Theme.switcherTop - height / 2)
    width: content.width + 2 * Theme.shadowRoom
    height: content.height + 2 * Theme.shadowRoom
    flags: Qt.ToolTip | Qt.FramelessWindowHint
    color: "transparent"
    // KWin only gives the windows after it made this one.
    visible: content.count > 0
    Component.onCompleted: Theme.blurAvailable = CompositorGlass.isAvailable()

    AppearanceFollower {}
    WindowShape {
        window: root
        input: [Qt.rect(content.x, content.y, content.width, content.height)]
        glass: input
        radius: Theme.switcherRadius
        blurred: Theme.effectiveGlass > 0
    }
    SwitcherContent {
        id: content

        x: Theme.shadowRoom
        y: Theme.shadowRoom
        width: Math.round(implicitWidth)
        height: Math.round(implicitHeight)
        widest: root.monitor.width - 2 * Theme.switcherMargin
        windows: root.windows
        currentIndex: root.currentIndex
        onChosen: index => root.chosen(index)
    }
}
