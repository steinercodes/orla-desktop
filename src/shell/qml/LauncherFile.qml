import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files

// A file that the launcher found: a .nav of design/orla-kit.css, as design/Main.dc.html has it there.
T.AbstractButton {
    id: root

    required property fileEntry entry
    // The one that Enter opens from the search field.
    property bool first: false
    readonly property string folder: FileFacts.placeOf(entry)

    implicitHeight: Theme.launcherFileHeight
    hoverEnabled: true
    text: entry.name
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.description: folder

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.sideItemRadius
        color: root.hovered || root.first ? Theme.fill2 : Qt.alpha(Theme.fill2, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            inset: true
            controlRadius: Theme.sideItemRadius
        }
    }
    contentItem: Item {
        FilePicture {
            id: picture

            x: Theme.sideItemPadding
            anchors.verticalCenter: parent.verticalCenter
            width: Theme.launcherFileIconSize
            height: Theme.launcherFileIconSize
            entry: root.entry
            iconSize: Theme.launcherFileIconSize
            plain: true
        }
        // Each of them gets what it needs, and the name has at least half of what there is.
        Item {
            id: room

            readonly property real gap: Theme.sideItemGap
            readonly property real start: picture.x + picture.width + gap
            readonly property real extent: parent.width - start - Theme.sideItemPadding
            readonly property real placeWidth: Math.min(place.implicitWidth, Math.max(extent / 2, extent - gap - Math.ceil(name.implicitWidth)))

            Label {
                id: name

                x: room.start
                y: Math.round((root.height - height) / 2)
                width: room.extent - room.gap - room.placeWidth
                text: root.text
                color: root.hovered || root.first ? Theme.ink : Theme.ink2
                elide: Text.ElideRight
                Accessible.ignored: true
            }
            Label {
                id: place

                x: room.start + room.extent - width
                y: Math.round((root.height - height) / 2)
                width: Math.ceil(room.placeWidth)
                text: root.folder
                size: Theme.f1
                color: Theme.frameInk3
                elide: Text.ElideMiddle
                Accessible.ignored: true
            }
        }
    }
}
