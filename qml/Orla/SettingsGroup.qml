import QtQuick

// .set in design/orla-kit.css: a group of SettingsRow, one under the other.
Rectangle {
    id: root

    default property alias rows: column.data
    // The name of the group for assistive programs.
    property string label: ""

    implicitWidth: column.implicitWidth + 2 * Theme.groupPadding
    implicitHeight: column.height + 2 * Theme.groupVerticalPadding
    radius: Theme.groupRadius
    color: Theme.fill
    Accessible.role: Accessible.Grouping
    Accessible.name: label

    Column {
        id: column

        x: Theme.groupPadding
        y: Theme.groupVerticalPadding
        width: root.width - 2 * Theme.groupPadding
    }
}
