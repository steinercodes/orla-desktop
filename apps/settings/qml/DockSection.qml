import Orla.Settings

Section {
    readonly property bool isVertical: Desktop.arrangement.dockPosition === "left" || Desktop.arrangement.dockPosition === "right"

    name: "dock"
    title: qsTr("Dock")
    note: qsTr("Position, size and pinned applications")
    symbol: "desktop"
    head: PreviewHead {}
    groups: [
        {
            title: "",
            rows: [
                choice(qsTr("Position"), "", [["bottom", qsTr("At the bottom")], ["left", qsTr("Left")], ["right", qsTr("Right")], ["top", qsTr("At the top")]],
                    Desktop.arrangement.dockPosition, position => Desktop.arrangement.dockPosition = position),
                choice(qsTr("Shape"), "", [["float", qsTr("Floating")], ["edge", qsTr("From end to end")]],
                    Desktop.arrangement.dockStyle, style => Desktop.arrangement.dockStyle = style),
                choice(qsTr("Alignment"), "", [["start", qsTr("At the start")], ["center", qsTr("Center")], ["end", qsTr("End")]],
                    Desktop.arrangement.dockAlignment, alignment => Desktop.arrangement.dockAlignment = alignment),
                range(qsTr("Size"), "", Desktop.arrangement.dockSize, 30, 68, " px", size => Desktop.arrangement.dockSize = size)
            ]
        },
        {
            title: qsTr("Behavior"),
            rows: [
                toggle(qsTr("Show the names of the windows"),
                    isVertical ? qsTr("Only works with the dock at the bottom or at the top") : qsTr("Each open window becomes a button"),
                    Desktop.arrangement.dockLabels, on => Desktop.arrangement.dockLabels = on),
                toggle(qsTr("Magnify under the pointer"), qsTr("The icons grow near the pointer"), Desktop.arrangement.dockMagnifies,
                    on => Desktop.arrangement.dockMagnifies = on),
                toggle(qsTr("Hide automatically"), qsTr("Moves away when a window comes near"), Desktop.arrangement.dockHides,
                    on => Desktop.arrangement.dockHides = on)
            ]
        },
        {
            title: qsTr("Pinned applications"),
            isLong: true,
            rows: Programs.list.map(program => Object.assign(
                toggle(program.name, "", Desktop.pins.includes(program.id), on => Desktop.setPinned(program.id, on)),
                { icon: program.icon, ownIcon: program.ownIcon }))
        }
    ]
}
