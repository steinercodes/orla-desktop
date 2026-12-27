import Orla.Settings

Section {
    readonly property arrangement now: Desktop.arrangement

    name: "style"
    title: qsTr("Styles")
    note: qsTr("Choose an arrangement with a click. Your files and windows stay the same")
    symbol: "grid"
    head: StylesHead {}
    groups: [
        {
            title: qsTr("Adjust one part at a time"),
            rows: [
                link(qsTr("Bar"), nameOf([["top", qsTr("At the top")], ["bottom", qsTr("At the bottom")], ["off", qsTr("With the dock")]], now.barPosition),
                    "sliders", "bar"),
                link(qsTr("Dock"), nameOf([["bottom", qsTr("At the bottom")], ["top", qsTr("At the top")], ["left", qsTr("On the left")], ["right", qsTr("On the right")]],
                    now.dockPosition), "desktop", "dock"),
                link(qsTr("Windows"), (now.buttonSide === "left" ? qsTr("Buttons on the left, corners of %1 px") : qsTr("Buttons on the right, corners of %1 px"))
                    .arg(Appearance.windowRadius), "max", "windows")
            ]
        }
    ]
}
