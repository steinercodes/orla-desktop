pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Settings
import Orla.Shell

// The theme and the accent color. The sea behind follows both.
WelcomePage {
    id: root

    title: qsTr("Day or night?")
    note: qsTr("Choose the theme and the color of the highlights. The sea changes with you.")

    ThemeCards { width: parent.width }
    SettingsGroup {
        width: parent.width

        SettingsRow {
            title: qsTr("Accent color")
            note: Appearance.accent === "custom" ? qsTr("Custom") : Theme.selectedAccent.name

            Row {
                id: colors

                function go(step) {
                    const all = Array.from(children).filter(child => child instanceof Swatch)
                    all[all.findIndex(one => one.activeFocus) + step]?.forceActiveFocus(Qt.TabFocusReason)
                }

                padding: Theme.swatchRingGap + Theme.swatchRingWidth
                spacing: Theme.cardSpacing
                Accessible.role: Accessible.Grouping
                Accessible.name: qsTr("Accent color")
                Keys.onLeftPressed: go(-1)
                Keys.onRightPressed: go(1)

                Repeater {
                    model: Theme.accentIds

                    Swatch {
                        required property string modelData

                        text: Theme.accents[modelData].name
                        tone: Theme.accentColor(modelData)
                        checked: Appearance.accent === modelData
                        onClicked: Appearance.accent = modelData
                    }
                }
            }
        }
    }
}
