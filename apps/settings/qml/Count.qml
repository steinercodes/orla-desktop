import QtQml.Models

// This many items. A Repeater with a number makes all of its items again when the number changes, and the keyboard would
// lose its place; with this one, only those of the end come and go.
ListModel {
    id: root

    property int wanted: 0

    onWantedChanged: {
        if (count > wanted) {
            remove(wanted, count - wanted)
        }
        while (count < wanted) {
            append({ item: count })
        }
    }
}
