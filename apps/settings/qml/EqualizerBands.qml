pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla

// The five bands of the equalizer: .eqs of design/orla-kit.css.
Item {
    id: root

    required property var gains

    signal changed(gains: var)

    readonly property var bands: [qsTr("60"), qsTr("230"), qsTr("910"), qsTr("3.6 k"), qsTr("14 k")]
    readonly property var hertz: [60, 230, 910, 3600, 14000]

    implicitHeight: row.height + Theme.bandsTop + Theme.bandsBottom
    Accessible.role: Accessible.Grouping
    Accessible.name: qsTr("Equalizer")

    Row {
        id: row

        x: Theme.bandsPadding
        y: Theme.bandsTop
        width: parent.width - 2 * x
        spacing: Theme.bandsGap

        Repeater {
            model: root.bands

            Column {
                id: band

                required property int index
                required property string modelData

                width: (row.width - 4 * row.spacing) / 5
                spacing: Theme.bandsGap

                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: (slider.value > 0 ? "+" : "") + Math.round(slider.value)
                    size: Theme.f1
                    tabularDigits: true
                    Accessible.ignored: true
                }
                T.Slider {
                    id: slider

                    function store() {
                        const gains = Array.from(root.gains)
                        gains[band.index] = Math.round(value)
                        root.changed(gains)
                    }

                    anchors.horizontalCenter: parent.horizontalCenter
                    width: Theme.bandWidth
                    height: Theme.bandHeight
                    orientation: Qt.Vertical
                    from: -12
                    to: 12
                    stepSize: 1
                    snapMode: T.Slider.SnapAlways
                    value: root.gains[band.index]
                    onMoved: later.start()
                    onPressedChanged: {
                        if (!pressed) {
                            later.stop()
                            store()
                            value = Qt.binding(() => root.gains[band.index])
                        }
                    }
                    Accessible.name: qsTr("%1 hertz").arg(root.hertz[band.index])
                    Accessible.description: qsTr("%1 decibels").arg(Math.round(value))

                    // Enough to hear each change while the slider moves.
                    Timer {
                        id: later

                        interval: 60
                        onTriggered: slider.store()
                    }
                    background: Rectangle {
                        x: (slider.width - width) / 2
                        width: Theme.bandTrackWidth
                        height: slider.height
                        radius: width / 2
                        color: Theme.fill2
                    }
                    handle: Rectangle {
                        x: (slider.width - width) / 2
                        y: slider.visualPosition * (slider.height - height)
                        width: Theme.bandKnobSize
                        height: width
                        radius: width / 2
                        color: Theme.accent

                        Rectangle {
                            z: -1
                            anchors.fill: parent
                            anchors.margins: -Theme.bandKnobLine
                            radius: width / 2
                            color: Theme.sheet
                        }
                        FocusRing {
                            byKeyboard: slider.visualFocus
                            focused: slider.activeFocus
                            controlRadius: parent.radius
                        }
                    }
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: band.modelData
                    size: Theme.f0
                    color: Theme.ink3
                    tabularDigits: true
                    Accessible.ignored: true
                }
            }
        }
    }
}
