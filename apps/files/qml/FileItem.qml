pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files
import Orla.Settings

// A file in a grid (.fi of design/orla-kit.css) or in a list (.fr). Its place, and what happens with it, are of the list.
FocusScope {
    id: root

    required property fileEntry entry
    required property bool grid
    property bool selected: false
    property bool hovered: false
    // It was cut, and leaves when somebody pastes it.
    property bool leaving: false
    // The keyboard is here.
    property bool byKeyboard: false
    // Something is dragged over it, and goes into it when it is let go.
    property bool receives: false
    property bool renaming: false
    // How many things a folder has, or -1.
    property int items: -1
    // Where it is, instead of its type: in a search, and in the last changes.
    property bool tellsPlace: false

    readonly property string folderPath: entry.path === "" ? "" : Places.shortPath(entry.path.slice(0, Math.max(1, entry.path.lastIndexOf("/"))))
    readonly property string kind: tellsPlace ? folderPath : entry.typeName
    readonly property string date: FileTexts.date(entry.modified, Desktop.hours24)
    readonly property string size: !entry.folder ? FileTexts.size(entry.size) : items >= 0 ? FileTexts.items(items) : ""

    signal renamed(name: string)
    signal givenUp()

    Accessible.role: Accessible.ListItem
    Accessible.name: entry.name
    Accessible.description: [entry.broken ? qsTr("Broken link") : kind, date, size].filter(Boolean).join(", ")
    Accessible.selectable: true
    Accessible.selected: selected
    Accessible.focusable: true

    Rectangle {
        id: back

        anchors.fill: parent
        radius: root.receives ? Theme.dropRadius : root.grid ? Theme.fileTileRadius : Theme.fileRowRadius
        color: root.receives ? Theme.selection2
            : root.selected ? root.hovered && root.grid ? Theme.selection2 : Theme.selection
            : root.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)
        border.width: root.receives ? Theme.dropLine : 0
        border.color: Theme.accent

        // The color alone does not tell it from the others.
        InnerLine {
            visible: Theme.highContrast && root.selected
            border.color: Theme.accent
        }
        FocusRing {
            inset: true
            byKeyboard: root.activeFocus && root.byKeyboard && !root.renaming
            focused: root.activeFocus && !root.renaming
            controlRadius: back.radius
        }
    }
    Item {
        id: inside

        anchors.fill: parent
        opacity: root.leaving ? Theme.cutOpacity : 1
        layer.enabled: root.leaving

        FilePicture {
            id: picture

            x: root.grid ? Math.round((parent.width - width) / 2) : Theme.fileRowPadding
            y: root.grid ? Theme.fileTileTop + Math.round((Theme.filePlaceHeight - height) / 2) : Math.round((parent.height - height) / 2)
            width: implicitWidth
            height: implicitHeight
            entry: root.entry
            iconSize: root.grid ? Theme.fileIconSize : Theme.fileRowIconSize
            pictureWidth: root.grid ? Theme.filePictureWidth : Theme.fileRowPictureWidth
            pictureHeight: root.grid ? Theme.filePictureHeight : Theme.fileRowIconSize
        }
        FileColumns {
            id: columns

            anchors.fill: parent
        }
        Label {
            id: name

            visible: !root.renaming
            x: root.grid ? Theme.fileTilePadding : picture.x + picture.width + Theme.fileRowIconGap
            y: root.grid ? Theme.fileTileTop + Theme.filePlaceHeight + Theme.fileTileSpacing : 0
            width: root.grid ? parent.width - 2 * x : columns.nameEnd - x
            height: root.grid ? implicitHeight : parent.height
            text: root.entry.name
            size: root.grid ? Theme.f1 : Theme.f2
            leading: root.grid ? Theme.fileNameLeading : Theme.pageLeading
            horizontalAlignment: root.grid ? Text.AlignHCenter : Text.AlignLeft
            wrapMode: root.grid ? Text.WrapAtWordBoundaryOrAnywhere : Text.NoWrap
            maximumLineCount: root.grid ? 2 : 1
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        // Those of a list. A grid never makes them.
        Loader {
            anchors.fill: parent
            active: !root.grid || item !== null
            visible: !root.grid
            sourceComponent: Item {
                component Fact: Label {
                    height: parent?.height ?? 0
                    size: Theme.f1
                    color: Theme.ink2
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }

                Fact {
                    visible: columns.showsKind
                    x: columns.kindStart
                    width: columns.kindWidth
                    text: root.kind
                }
                Fact {
                    visible: columns.showsAll
                    x: columns.dateStart
                    width: Theme.fileDateWidth
                    text: root.date
                    tabularDigits: true
                }
                Fact {
                    visible: columns.showsAll
                    x: columns.sizeStart
                    width: Theme.fileSizeWidth
                    horizontalAlignment: Text.AlignRight
                    text: root.size
                    tabularDigits: true
                }
            }
        }
    }
    Loader {
        active: root.renaming
        focus: root.renaming
        x: root.grid ? Theme.fileTilePadding : name.x
        y: root.grid ? name.y : Math.round((root.height - height) / 2)
        width: name.width
        height: Theme.fileNameFieldHeight
        sourceComponent: NameField {
            name: root.entry.name
            folder: root.entry.folder
            centered: root.grid
            onAccepted: name => root.renamed(name)
            onGivenUp: root.givenUp()
        }
    }
}
