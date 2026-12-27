pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Orla
import Orla.App
import Orla.Services
import Orla.Settings

// The timer. The session tells its end, also without this window: src/services/countdown_bell.h.
Page {
    id: root

    property bool running: true
    property real remaining: 0
    property date end
    readonly property real share: Math.min(1, remaining / (Countdown.total * 1000))
    readonly property list<int> presets: [1, 5, 10, 25, 45]
    readonly property bool isPaused: !Countdown.running && remaining > 0 && remaining < Countdown.total * 1000

    // Nobody told the end: this runs outside of a session of Orla.
    signal missed()

    function look() {
        remaining = Countdown.left()
        end = Countdown.end()
    }
    function takeKeyboard() {
        going.forceActiveFocus(Qt.TabFocusReason)
    }

    topPadding: Theme.timerPadding + Math.max(0, height - 2 * Theme.timerPadding - inside.height) / 2
    bottomPadding: Theme.timerPadding
    sidePadding: Theme.timerPadding
    maximumWidth: Infinity
    onRunningChanged: look()
    Component.onCompleted: look()

    Connections {
        target: Countdown
        function onChanged() { root.look() }
    }
    Timer {
        running: root.running && Countdown.running && root.remaining > 0
        // Without motion, only when the digits change.
        interval: Theme.motionEnabled ? Theme.clockHandStep : root.remaining % 1000 + 1
        repeat: true
        onTriggered: root.look()
    }
    Timer {
        running: Countdown.running && root.remaining <= 0
        interval: 10000
        onTriggered: {
            if (Countdown.finish()) {
                root.missed()
            }
        }
    }
    Clock {
        id: here

        hours24: Desktop.hours24
    }
    Column {
        id: inside

        width: parent?.width ?? 0
        spacing: Theme.timerPadding

        Item {
            objectName: "ring"
            anchors.horizontalCenter: parent.horizontalCenter
            width: Theme.timerRingSize
            height: Theme.timerRingSize

            component Arc: ShapePath {
                id: arc

                property real share: 1

                fillColor: "transparent"
                strokeWidth: Theme.timerRingWidth
                capStyle: ShapePath.RoundCap

                PathAngleArc {
                    centerX: Theme.timerRingSize / 2
                    centerY: Theme.timerRingSize / 2
                    radiusX: Theme.timerRingRadius
                    radiusY: Theme.timerRingRadius
                    startAngle: -90
                    sweepAngle: 360 * arc.share
                }
            }

            Shape {
                anchors.fill: parent
                preferredRendererType: Theme.shapeRenderer

                Arc { strokeColor: Theme.fill2 }
                Arc {
                    share: root.share
                    strokeColor: root.share > 0 ? Theme.accent : "transparent"
                }
            }
            TextColumn {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width

                Label {
                    width: parent.width
                    text: DurationText.seconds(root.remaining)
                    size: Theme.timerTimeSize
                    weight: 300
                    leading: 1
                    letterSpacing: Theme.watchTimeSpacing
                    tabularDigits: true
                    horizontalAlignment: Text.AlignHCenter
                    Accessible.name: qsTr("%1 left").arg(DurationText.spoken(root.remaining))
                }
                Item {
                    width: 1
                    height: Theme.timerStateTop
                }
                Label {
                    width: parent.width
                    text: {
                        if (root.remaining <= 0) {
                            return qsTr("ended")
                        }
                        return Countdown.running ? qsTr("until %1").arg(here.text(root.end)) : root.isPaused ? qsTr("paused") : qsTr("ready")
                    }
                    color: Theme.ink2
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }
        Presets {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: !Countdown.running
            maximumWidth: inside.width
            presets: root.presets
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: Theme.watchButtonGap

            Button {
                width: Math.max(implicitWidth, Theme.watchButtonLeast)
                text: qsTr("Reset")
                onClicked: Countdown.reset()
            }
            Button {
                id: going

                width: Math.max(implicitWidth, Theme.watchButtonLeast)
                primary: true
                text: Countdown.running ? qsTr("Pause") : root.isPaused ? qsTr("Continue") : qsTr("Start")
                onClicked: Countdown.toggle()
            }
        }
    }
}
