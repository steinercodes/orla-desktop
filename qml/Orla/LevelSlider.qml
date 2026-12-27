import QtQuick

// A slider over a value that a service of the system keeps, which may change on its own.
Slider {
    id: root

    property int level: 0

    // While the person moves it.
    signal chosen(percent: int)
    // And at the end.
    signal settled()

    to: 100
    stepSize: 1
    snapMode: Slider.SnapAlways
    value: level
    onMoved: {
        chosen(Math.round(value))
        if (!pressed) {
            value = Qt.binding(() => root.level)
            settled()
        }
    }
    onPressedChanged: {
        if (!pressed) {
            value = Qt.binding(() => root.level)
            settled()
        }
    }
    Accessible.description: qsTr("%1%").arg(Math.round(value))
}
