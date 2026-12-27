import QtQuick

// repeat(auto-fill, minmax(…, 1fr)): as many equal columns as fit, and each row as high as its highest card. The arrows
// go from one card to the other.
Item {
    id: root

    default property alias cards: root.data
    required property real minimumWidth
    property real spacing: Theme.cardSpacing
    // "auto-fit": without empty columns.
    property bool fits: false

    readonly property var shown: Array.from(children).filter(card => card.visible && card.implicitHeight > 0)
    // Of the last time that they were laid out.
    property int columns: 1

    function layOut() {
        const most = Math.max(1, Math.floor((width + spacing) / (minimumWidth + spacing)))
        columns = fits ? Math.max(1, Math.min(most, shown.length)) : most
        const cardWidth = (width - (columns - 1) * spacing) / columns
        let y = 0
        for (let first = 0; first < shown.length; first += columns) {
            const row = shown.slice(first, first + columns)
            // On whole pixels, or the lines of the cards would be soft.
            row.forEach((card, column) => {
                card.x = Math.round(column * (cardWidth + spacing))
                card.width = Math.round(column * (cardWidth + spacing) + cardWidth) - card.x
            })
            const height = Math.max(...row.map(card => card.implicitHeight))
            row.forEach(card => {
                card.y = y
                card.height = height
            })
            y += height + spacing
        }
        implicitHeight = Math.max(0, y - spacing)
    }
    function move(step) {
        const index = shown.findIndex(card => card.activeFocus)
        shown[index + step]?.forceActiveFocus(Qt.TabFocusReason)
    }

    Accessible.role: Accessible.Grouping
    Keys.onLeftPressed: move(-1)
    Keys.onRightPressed: move(1)
    Keys.onUpPressed: move(-columns)
    Keys.onDownPressed: move(columns)
    onWidthChanged: layOut()
    onShownChanged: later.restart()
    Component.onCompleted: layOut()

    // The height of a card follows its texts.
    Timer {
        id: later

        interval: 0
        onTriggered: root.layOut()
    }
    Connections {
        target: Theme
        function onTextScaleChanged() { later.restart() }
        function onFontIdChanged() { later.restart() }
    }
}
