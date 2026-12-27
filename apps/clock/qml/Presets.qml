pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// How long the timer lasts: some usual times, and one minute more or less. The lines are centered, which Flow does not
// do.
Item {
    id: root

    required property list<int> presets
    property real maximumWidth: 0
    readonly property int count: presets.length + 2

    function place() {
        const items = []
        for (let i = 0; i < count; ++i) {
            const item = i === 0 ? less : i === count - 1 ? more : times.itemAt(i - 1)
            if (!item) {
                return
            }
            items.push(item)
        }
        const lines = [[]]
        let used = 0
        for (const item of items) {
            const line = lines[lines.length - 1]
            if (line.length > 0 && used + Theme.timerPresetGap + item.width > maximumWidth) {
                lines.push([item])
                used = item.width
            } else {
                used += (line.length > 0 ? Theme.timerPresetGap : 0) + item.width
                line.push(item)
            }
        }
        const widths = lines.map(line => line.reduce((sum, item) => sum + item.width, (line.length - 1) * Theme.timerPresetGap))
        const widest = Math.max(...widths)
        lines.forEach((line, row) => {
            let x = (widest - widths[row]) / 2
            for (const item of line) {
                item.x = x
                item.y = row * (Theme.controlHeight + Theme.timerPresetGap)
                x += item.width + Theme.timerPresetGap
            }
        })
        implicitWidth = widest
        implicitHeight = lines.length * (Theme.controlHeight + Theme.timerPresetGap) - Theme.timerPresetGap
    }

    component Step: Button {
        id: step

        required property string sign
        required property int by

        width: Theme.controlHeight
        leftPadding: 0
        rightPadding: 0
        Accessible.name: text
        contentItem: Item {
            Icon {
                anchors.centerIn: parent
                name: step.sign
                iconSize: Theme.smallIconSize
                iconColor: Theme.ink
            }
        }
        autoRepeat: true
        onClicked: Countdown.set(Countdown.total + step.by)
    }

    width: implicitWidth
    height: implicitHeight
    onMaximumWidthChanged: place()
    Component.onCompleted: place()
    Connections {
        target: Theme
        function onTextFactorChanged() { Qt.callLater(root.place) }
    }

    Step {
        id: less

        sign: "minus"
        by: -60
        text: qsTr("One minute less")
    }
    Repeater {
        id: times

        model: root.presets

        Button {
            id: time

            required property int modelData

            checked: Countdown.total === modelData * 60
            text: qsTr("%1 min").arg(modelData)
            tabularDigits: true
            Accessible.role: Accessible.RadioButton
            Accessible.checkable: true
            Accessible.checked: checked
            onWidthChanged: root.place()
            onClicked: Countdown.set(modelData * 60)
        }
    }
    Step {
        id: more

        sign: "plus"
        by: 60
        text: qsTr("One minute more")
    }
}
