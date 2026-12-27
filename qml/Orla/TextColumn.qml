import QtQuick

// Texts and other items one below the other, as a browser puts them: the heights of the lines are added as they are, and
// only the place of each one is rounded. With rounded heights a long list would drift away from the design.
Item {
    id: root

    property real spacing: 0
    // The part of a pixel that was rounded off where this column itself starts. An item inside with the same property
    // gets its own.
    property real offset: 0
    readonly property real exactHeight: layout.height
    readonly property var layout: measured(additions)
    // An item of a repeater is a child of this one before it is in its order among the others, and nothing else tells
    // when that is so.
    property int additions: 0
    property list<Repeater> followed: []

    implicitHeight: Math.round(offset + exactHeight)
    onChildrenChanged: {
        for (const child of children) {
            if (child instanceof Repeater && !followed.includes(child)) {
                followed.push(child)
                child.itemAdded.connect(() => { ++additions })
            }
        }
    }
    onLayoutChanged: arrange()
    onOffsetChanged: arrange()

    // Whatever this reads is part of the binding of "layout".
    function measured(turn) {
        const places = []
        let y = 0
        for (const child of children) {
            if (!child.visible || child instanceof Repeater) {
                continue
            }
            y += places.length > 0 ? spacing : 0
            places.push({ item: child, y: y })
            y += child.exactHeight ?? child.height
        }
        return { places: places, height: y, turn: turn }
    }
    function arrange() {
        for (const { item, y } of layout.places) {
            item.y = Math.round(offset + y)
            if (item.offset !== undefined) {
                item.offset = offset + y - item.y
            }
        }
    }
}
