pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Settings
import Orla.Shell

// The six styles of the design.
WelcomePage {
    id: root

    title: qsTr("Where does everything go?")
    note: qsTr("Six arrangements of the bar, the dock and the windows. Later you can adjust each part.")

    CardGrid {
        width: parent.width
        minimumWidth: Theme.styleCardMinimumWidth
        Accessible.name: qsTr("Styles")

        Repeater {
            model: Styles.ids

            StyleCard {
                required property string modelData

                text: StyleNames.texts[modelData][0]
                note: StyleNames.texts[modelData][1]
                arrangement: Styles.arrangement(modelData)
                windowRadius: Styles.windowRadius(modelData)
                checked: Desktop.style === modelData
                onClicked: Desktop.style = modelData
            }
        }
    }
}
