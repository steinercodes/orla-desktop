import Orla.Files
import Orla.Settings

Section {
    name: "access"
    title: qsTr("Accessibility")
    note: qsTr("Reading, contrast and motion")
    symbol: "info"
    groups: [
        {
            title: qsTr("See"),
            rows: [
                toggle(qsTr("High contrast"), qsTr("Stronger lines and texts, without transparency"), Appearance.highContrast,
                    on => Appearance.highContrast = on),
                range(qsTr("Text size"), "", Appearance.textScale, 85, 135, "%", size => Appearance.textScale = size, 5),
                toggle(qsTr("Large pointer"), "", Appearance.bigPointer, on => Appearance.bigPointer = on)
            ]
        },
        {
            title: qsTr("Move and navigate"),
            rows: [
                toggle(qsTr("Reduce motion"), qsTr("Direct changes in place of animations"), !Appearance.motion, on => Appearance.motion = !on),
                toggle(qsTr("Highlight what has the focus"), qsTr("A strong outline when navigating with the keyboard or clicking"), Appearance.strongFocus,
                    on => Appearance.strongFocus = on),
                toggle(qsTr("Open with one click"), "", FilePreferences.oneClick, on => FilePreferences.oneClick = on)
            ]
        }
    ]
}
