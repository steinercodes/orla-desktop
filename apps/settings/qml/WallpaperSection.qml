import Orla.Settings

Section {
    name: "wall"
    title: qsTr("Wallpaper")
    note: qsTr("The picture behind everything, and what it does")
    symbol: "wall"
    head: WallpaperHead {}
    groups: [
        {
            title: "",
            rows: [
                choice(qsTr("Fit of the picture"), "", [["cover", qsTr("Fill")], ["contain", qsTr("Whole")], ["center", qsTr("Center")], ["tile", qsTr("Repeat")]],
                    Desktop.wallpaperFit, fit => Desktop.wallpaperFit = fit),
                range(qsTr("Blur"), "", Desktop.wallpaperBlur, 0, 40, " px", blur => Desktop.wallpaperBlur = blur),
                range(qsTr("Darken"), "", Desktop.wallpaperDim, 0, 70, "%", dim => Desktop.wallpaperDim = dim)
            ]
        },
        {
            title: qsTr("Variation"),
            rows: [
                list(qsTr("Change on its own"), qsTr("Goes through the five wallpapers of the system"),
                    [[0, qsTr("Never")], [1, qsTr("Every minute")], [15, qsTr("Every 15 minutes")], [60, qsTr("Every hour")]],
                    Desktop.wallpaperMinutes, minutes => Desktop.wallpaperMinutes = minutes),
                toggle(qsTr("A wallpaper for each desktop"), qsTr("Choose it in Desktops"), Desktop.wallpaperPerDesktop,
                    on => Desktop.wallpaperPerDesktop = on)
            ]
        }
    ]
}
