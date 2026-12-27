pragma ComponentBehavior: Bound
import QtQuick
import Orla

// The state of the computer in the bar or in the dock, which opens the quick panel. The wheel over it changes the volume.
BarButton {
    id: root

    required property list<string> symbols
    // Of the battery, in percent, or -1 without one.
    property int battery: -1
    property bool charging: false
    property bool showsPercent: false
    // .stq of design/orla-kit.css instead of a button of .isl. In a vertical dock the symbols are in a column.
    property bool inDock: false
    property bool vertical: false

    signal volumeStepped(step: int)

    text: qsTr("Quick settings")
    implicitWidth: vertical ? Theme.dockClockWidth : row.implicitWidth + 2 * Theme.islandButtonPadding
    implicitHeight: vertical ? row.implicitHeight + 2 * Theme.dockClockPadding : inDock ? Theme.islandHeight : Theme.islandButtonHeight
    Accessible.role: Accessible.ButtonMenu
    contentItem: Item {
        Grid {
            id: row

            anchors.centerIn: parent
            // An empty column would still have its space.
            columns: root.vertical ? 1 : root.symbols.length + (battery.visible ? 1 : 0) + (percent.visible ? 1 : 0)
            horizontalItemAlignment: Grid.AlignHCenter
            verticalItemAlignment: Grid.AlignVCenter
            spacing: root.vertical ? Theme.dockStatesColumnGap : root.inDock ? Theme.dockStatesGap : Theme.barStatesGap

            Repeater {
                model: root.symbols

                Icon {
                    required property string modelData

                    name: modelData
                    iconSize: Theme.iconSize
                    iconColor: Theme.ink
                }
            }
            BatterySymbol {
                id: battery

                visible: root.battery >= 0
                percent: root.battery
                charging: root.charging
            }
            Label {
                id: percent

                visible: root.battery >= 0 && root.showsPercent
                text: qsTr("%1%").arg(root.battery)
                size: Theme.f1
                tabularDigits: true
                Accessible.ignored: true
            }
        }
    }

    WheelHandler {
        // A touchpad turns it in small parts.
        property int turned: 0

        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        onWheel: event => {
            turned += event.angleDelta.y
            const steps = Math.trunc(turned / 120)
            if (steps !== 0) {
                turned -= 120 * steps
                root.volumeStepped(steps)
            }
        }
        onActiveChanged: turned = 0
    }
}
