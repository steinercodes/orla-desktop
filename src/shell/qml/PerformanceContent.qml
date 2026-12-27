pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// How much of the computer is in use, on the desktop. The prototype does not have it: the owner of the design asked for it,
// and it has the shape of .wgt, the bars of .osd, and the temperatures in the smallest letters.
Glass {
    id: root

    // In percent, and -1 for what this computer does not tell.
    property int processor: ComputerLoad.processor
    property int memory: ComputerLoad.memory
    property int graphics: ComputerLoad.graphics
    property list<partTemperature> temperatures: ComputerLoad.temperatures
    readonly property var parts: [{ name: qsTr("CPU"), value: processor }, { name: qsTr("Memory"), value: memory }, { name: qsTr("GPU"), value: graphics }]
        .filter(part => part.value >= 0)

    function nameOf(part) {
        return ({ processor: qsTr("CPU"), graphics: qsTr("GPU"), disc: qsTr("Disc"), board: qsTr("Board") })[part] ?? ""
    }

    implicitWidth: Theme.widgetWidth
    implicitHeight: column.implicitHeight + 2 * Theme.widgetVerticalPadding
    radius: Theme.widgetRadius
    Accessible.role: Accessible.StaticText
    Accessible.name: [title.text, ...parts.map(part => qsTr("%1 %2%").arg(part.name).arg(part.value)),
        ...temperatures.map(one => qsTr("%1 at %2 degrees").arg(nameOf(one.part)).arg(one.degrees))].join(". ")

    Column {
        id: column

        x: Theme.widgetPadding
        y: Theme.widgetVerticalPadding
        width: parent.width - 2 * x
        spacing: Theme.agendaGap

        Label {
            id: title

            text: qsTr("Performance")
            weight: 600
            Accessible.ignored: true
        }
        Repeater {
            // As many as there are, so that a new value does not make them again.
            model: root.parts.length

            Column {
                id: line

                required property int index
                readonly property var part: root.parts[index] ?? { name: "", value: 0 }

                width: column.width
                spacing: Theme.performanceBarGap

                Item {
                    width: parent.width
                    height: name.height

                    Label {
                        id: name

                        width: parent.width - amount.width - Theme.meterTextGap
                        text: line.part.name
                        elide: Text.ElideRight
                        Accessible.ignored: true
                    }
                    Label {
                        id: amount

                        x: parent.width - width
                        text: qsTr("%1%").arg(line.part.value)
                        color: Theme.ink2
                        tabularDigits: true
                        Accessible.ignored: true
                    }
                }
                Rectangle {
                    width: parent.width
                    height: Theme.performanceBarHeight
                    radius: height / 2
                    color: Theme.fill2

                    Rectangle {
                        width: parent.width * line.part.value / 100
                        height: parent.height
                        radius: parent.radius
                        color: Theme.accent
                    }
                }
            }
        }
        // From one side to the other, and in two lines when the letters are large.
        Flow {
            id: warmth

            readonly property real taken: readings.count > 0 ? [...Array(readings.count).keys()].reduce((sum, i) => sum + (readings.itemAt(i)?.width ?? 0), 0) : 0

            visible: readings.count > 0
            width: parent.width
            spacing: Math.max(Theme.agendaGap, Math.floor((width - taken) / Math.max(1, readings.count - 1)))

            Repeater {
                id: readings

                model: root.temperatures.length

                Label {
                    required property int index
                    readonly property var one: root.temperatures[index] ?? { part: "", degrees: 0 }

                    text: qsTr("%1 %2°").arg(root.nameOf(one.part)).arg(one.degrees)
                    size: Theme.f0
                    color: Theme.ink2
                    tabularDigits: true
                    Accessible.ignored: true
                }
            }
        }
    }
}
