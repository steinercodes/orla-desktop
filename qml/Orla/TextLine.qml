pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T

// One line of text that a person writes, without anything around it. At about twice the size and reduced, for the same
// reason as Label: "roomWidth" and "roomHeight" are what it takes.
T.TextField {
    id: root

    property real size: Theme.f2
    property real roomWidth: 0
    property real roomHeight: 0
    readonly property bool isInMenu: options.isOpen
    readonly property int renderedSize: Math.round(size * 2)
    readonly property real reduction: size / renderedSize

    width: roomWidth / reduction
    height: roomHeight / reduction
    scale: reduction
    transformOrigin: Item.TopLeft
    verticalAlignment: TextInput.AlignVCenter
    color: Theme.ink
    selectionColor: Theme.accent
    selectedTextColor: Theme.accentInk
    selectByMouse: true
    clip: true
    font.family: Theme.fontFamily
    font.pixelSize: renderedSize
    font.variableAxes: ({
            wght: 400
        })
    font.hintingPreference: Font.PreferNoHinting
    onPressed: event => {
        if (event.button === Qt.RightButton) {
            options.openAt(event.x, event.y)
        }
    }
    Keys.onMenuPressed: options.openHere()

    FieldMenu {
        id: options

        field: root
    }
    cursorDelegate: TextCursor { field: root }
}
