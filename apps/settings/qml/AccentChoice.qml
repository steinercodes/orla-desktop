pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Settings

// The six colors of the design, and any other.
Flow {
    id: root

    property real maximumWidth: Infinity

    function go(step) {
        const swatches = Array.from(children).filter(child => child instanceof Swatch)
        swatches[swatches.findIndex(swatch => swatch.activeFocus) + step]?.forceActiveFocus(Qt.TabFocusReason)
    }

    width: Math.min(maximumWidth, 7 * Theme.swatchSize + 6 * spacing)
    spacing: Theme.swatchSpacing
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
    Swatch {
        text: qsTr("Choose another color")
        anyColor: !checked
        checked: Appearance.accent === "custom"
        onClicked: other.openWith(checked ? Appearance.customAccent : Theme.accent)

        ColorDialog { id: other }
    }
}
