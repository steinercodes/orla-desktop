import Orla.Settings

Section {
    name: "windows"
    title: qsTr("Windows")
    note: qsTr("Buttons, edges and places")
    symbol: "max"
    head: PreviewHead {}
    groups: [
        {
            title: qsTr("Buttons and title"),
            rows: [
                choice(qsTr("Side of the buttons"), "", [["left", qsTr("Left")], ["right", qsTr("Right")]],
                    Desktop.arrangement.buttonSide, side => Desktop.arrangement.buttonSide = side),
                choice(qsTr("Drawing of the buttons"), "", [["capsule", qsTr("Capsule")], ["flat", qsTr("Wide")], ["discs", qsTr("Discs")]],
                    Desktop.arrangement.buttonStyle, style => Desktop.arrangement.buttonStyle = style),
                choice(qsTr("Title"), "", [["left", qsTr("At the beginning")], ["center", qsTr("In the middle")]],
                    Desktop.arrangement.titleAlignment, alignment => Desktop.arrangement.titleAlignment = alignment),
                range(qsTr("Round corners"), "", Appearance.windowRadius, 0, 24, " px", radius => Appearance.windowRadius = radius),
                range(qsTr("Space between windows"), qsTr("For windows with a place and maximized ones"), Desktop.arrangement.gap, 0, 24, " px",
                    gap => Desktop.arrangement.gap = gap)
            ]
        },
        {
            title: qsTr("Places"),
            rows: [
                toggle(qsTr("Snap to the edges"), qsTr("Drag the window to a side, to a corner or to the top"), Desktop.windowsSnap,
                    on => Desktop.windowsSnap = on),
                toggle(qsTr("Suggest the window beside it"), qsTr("After a window took its place, offers the others to fill the screen"),
                    Desktop.windowsSuggest, on => Desktop.windowsSuggest = on)
            ]
        },
        {
            title: qsTr("Opening"),
            rows: [
                toggle(qsTr("Always open maximized"), "", Desktop.windowsMaximize, on => Desktop.windowsMaximize = on)
            ]
        },
        {
            title: qsTr("Arrange now"),
            rows: [
                Object.assign(row(qsTr("Windows of this desktop"), qsTr("Also in the Window menu"),
                    { kind: "button", value: qsTr("In a grid"), run: () => Desks.arrange("grid") },
                    { kind: "action", value: qsTr("Side by side"), symbol: "halfL", run: () => Desks.arrange("columns") },
                    { kind: "action", value: qsTr("Cascade"), symbol: "windows", run: () => Desks.arrange("cascade") }),
                    { reason: !Desks.available ? qsTr("The shell of Orla is not answering") : !Desks.arranges ? qsTr("The compositor is not answering") : "" })
            ]
        }
    ]
}
