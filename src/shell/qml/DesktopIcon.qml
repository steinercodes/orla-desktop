pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// A file on the desktop: .dico of design/orla-kit.css. Its place, and what happens with it, are of DesktopIcons.qml.
FocusScope {
    id: root

    required property fileEntry entry
    required property real iconSize
    property string name: entry.name
    property bool selected: false
    property bool hovered: false
    // It was cut, and leaves when somebody pastes it.
    property bool leaving: false
    // The keyboard is here.
    property bool byKeyboard: false
    // Something is dragged over it, and goes into it when it is let go.
    property bool receives: false
    property bool renaming: false
    // How much text fits in a line.
    readonly property real nameRoom: width - 2 * (Theme.desktopIconPadding + Theme.desktopNamePadding)

    signal renamed(name: string)
    signal givenUp()

    Accessible.role: Accessible.ListItem
    Accessible.name: name
    Accessible.description: entry.broken ? qsTr("Broken link") : entry.typeName
    Accessible.selectable: true
    Accessible.selected: selected
    Accessible.focusable: true

    Rectangle {
        id: back

        anchors.fill: parent
        radius: root.receives ? Theme.dropRadius : Theme.desktopIconRadius
        color: root.receives ? Theme.selection2 : root.selected ? Theme.desktopIconSelection
            : root.hovered ? Theme.desktopIconFill : Qt.alpha(Theme.desktopIconFill, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorAnimation { duration: Theme.quickDuration }
        }
        InnerLine {
            visible: root.receives || root.selected
            border.width: root.receives ? Theme.dropLine : 1
            border.color: root.receives ? Theme.accent : Theme.desktopIconLine
        }
        FocusRing {
            inset: true
            byKeyboard: root.activeFocus && root.byKeyboard && !root.renaming
            focused: root.activeFocus && !root.renaming
            controlRadius: back.radius
            line: Theme.overviewInk
        }
    }
    FilePicture {
        x: Math.round((parent.width - width) / 2)
        y: Theme.desktopIconTop
        width: root.iconSize
        height: root.iconSize
        opacity: root.leaving ? Theme.desktopCutOpacity : 1
        entry: root.entry
        iconSize: root.iconSize
        pictureWidth: root.iconSize
        pictureHeight: root.iconSize
        floats: true
    }
    Rectangle {
        id: plate

        visible: !root.renaming
        x: Math.round((parent.width - width) / 2)
        y: Theme.desktopIconTop + root.iconSize + Theme.desktopIconSpacing
        width: written.width + 2 * Theme.desktopNamePadding
        height: written.height + 2 * Theme.desktopNameVerticalPadding
        radius: Theme.desktopNameRadius
        color: root.selected ? Theme.accent : Theme.desktopNameFill

        ShaderEffectSource {
            id: letters

            anchors.fill: written
            visible: false
            sourceItem: written
        }
        Item {
            anchors.fill: written

            SoftShade {
                source: letters
                layers: root.selected ? [] : Theme.desktopNameShade
            }
        }
        Label {
            id: written

            x: Theme.desktopNamePadding
            y: Theme.desktopNameVerticalPadding
            width: Math.min(root.nameRoom, implicitWidth)
            text: root.name
            size: Theme.f1
            weight: 550
            leading: Theme.desktopNameLeading
            color: root.selected ? Theme.accentInk : Theme.overviewInk
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
    Loader {
        active: root.renaming
        focus: root.renaming
        x: Theme.desktopIconPadding
        y: plate.y
        width: root.width - 2 * x
        height: Theme.desktopNameFieldHeight
        sourceComponent: NameField {
            name: root.entry.name
            folder: root.entry.folder
            centered: true
            size: Theme.f1
            onAccepted: name => root.renamed(name)
            onGivenUp: root.givenUp()
        }
    }
}
