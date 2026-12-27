import QtQuick

// A slider over a value that a service of the system keeps, which may change on its own.
Slider {
    id: root

    property int level: 0
    readonly property int shownLevel: Math.min(level, to)
    // Around the mark of the usual values, so that a pointer finds it. The keys go through all of them.
    readonly property int reach: 3
    // Until it is released, with the last value. "pressed" is also true with a key.
    property bool byPointer: false

    // While the person moves it.
    signal chosen(percent: int)
    // And at the end.
    signal settled()

    to: 100
    stepSize: 1
    snapMode: Slider.SnapAlways
    value: shownLevel
    onMoved: {
        if (byPointer && goesOn && Math.abs(value - usual) <= reach) {
            value = usual
        }
        chosen(Math.round(value))
        if (!pressed) {
            value = Qt.binding(() => root.shownLevel)
            settled()
        }
    }
    onPressedChanged: {
        if (!pressed) {
            byPointer = false
            value = Qt.binding(() => root.shownLevel)
            settled()
        }
    }
    PointHandler { onActiveChanged: root.byPointer = root.byPointer || active }
    Accessible.description: qsTr("%1%").arg(Math.round(value))
}
