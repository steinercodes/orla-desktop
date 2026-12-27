import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Shell

// An application of the menu: .lapp of design/orla-kit.css.
T.AbstractButton {
    id: root

    required property appEntry entry
    // The one that Enter opens from the search field.
    property bool first: false
    // Changes go there little by little, and not at once.
    property bool lively: true

    implicitHeight: Theme.launcherItemTopPadding + Theme.launcherIconSize + Theme.launcherIconGap + name.implicitHeight
        + Theme.launcherItemBottomPadding
    hoverEnabled: true
    text: entry.name
    Accessible.role: Accessible.Button
    Accessible.name: text

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.launcherItemRadius
        color: root.hovered || root.first ? Theme.fill2 : Qt.alpha(Theme.fill2, 0)

        Behavior on color {
            enabled: Theme.motionEnabled && root.lively
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            inset: true
            controlRadius: Theme.launcherItemRadius
        }
    }
    contentItem: Item {
        AppEntryIcon {
            anchors.horizontalCenter: parent.horizontalCenter
            y: Theme.launcherItemTopPadding - (root.hovered && Theme.motionEnabled ? Theme.launcherIconLift : 0)
            entry: root.entry
            iconSize: Theme.launcherIconSize
            scale: root.down ? Theme.launcherPressedIconScale : 1

            Behavior on y {
                enabled: Theme.motionEnabled && root.lively
                NumberAnimation { duration: Theme.popDuration }
            }
        }
        Label {
            id: name

            y: Theme.launcherItemTopPadding + Theme.launcherIconSize + Theme.launcherIconGap
            x: Theme.launcherItemPadding
            width: parent.width - 2 * x
            horizontalAlignment: Text.AlignHCenter
            text: root.text
            size: Theme.f1
            weight: 550
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
}
