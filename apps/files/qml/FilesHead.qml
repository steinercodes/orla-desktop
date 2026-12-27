pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files

// The titles of the columns of a list, which also choose the order.
Item {
    id: root

    // The second one says where each file is, and not its type.
    property bool tellsPlace: false

    implicitHeight: Theme.fileHeadHeight

    component Title: T.AbstractButton {
        id: title

        required property string sorting
        property int alignment: Text.AlignLeft

        height: root.height
        focusPolicy: Qt.StrongFocus
        Accessible.name: qsTr("Sort by: %1").arg(text)
        Accessible.checkable: true
        Accessible.checked: FilePreferences.sorting === sorting
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
        onClicked: FilePreferences.sorting = sorting

        contentItem: Label {
            text: title.text + (FilePreferences.sorting === title.sorting ? " ↓" : "")
            size: Theme.f0
            weight: 600
            color: Theme.ink3
            horizontalAlignment: title.alignment
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        background: Item {
            FocusRing {
                inset: true
                byKeyboard: title.visualFocus
                focused: title.activeFocus
                controlRadius: Theme.crumbRadius
            }
        }
    }

    FileColumns {
        id: columns

        anchors.fill: parent
    }
    Title {
        x: Theme.fileRowPadding
        width: columns.nameEnd - x
        text: qsTr("Name")
        sorting: "name"
    }
    Title {
        visible: columns.showsKind
        x: columns.kindStart
        width: columns.kindWidth
        text: root.tellsPlace ? qsTr("Place") : qsTr("Type")
        sorting: "type"
    }
    Title {
        visible: columns.showsAll
        x: columns.dateStart
        width: Theme.fileDateWidth
        text: qsTr("Modified")
        sorting: "date"
    }
    Title {
        visible: columns.showsAll
        x: columns.sizeStart
        width: Theme.fileSizeWidth
        text: qsTr("Size")
        sorting: "size"
        alignment: Text.AlignRight
    }
}
