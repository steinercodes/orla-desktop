import QtQuick

// .find in design/orla-kit.css. Escape empties it, and closes what is around it only when it is already empty.
TextField {
    id: root

    // Not in the menu of applications, which closes at once.
    property bool emptiesOnEscape: true

    symbol: "search"

    Keys.onEscapePressed: event => {
        event.accepted = emptiesOnEscape && text !== ""
        if (event.accepted) {
            clear()
            edited()
        }
    }
}
