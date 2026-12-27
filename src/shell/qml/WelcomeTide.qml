import QtQuick
import Orla

// The state of the sea of the welcome, and how it moves from one to the other. WelcomeSea draws it, once for the whole
// monitor and once behind the glass.
QtObject {
    id: root

    // Of the monitor.
    required property size scene
    // Nobody sees it, or the person wants no movement.
    required property bool still

    property real phase: 0
    property real level: 0
    property real air: 1
    property point sun: Qt.point(.5, .655)
    // In high contrast, the words over it need the darkest sky.
    property real night: Theme.dark || Theme.highContrast ? 1 : 0
    // The palette of the light theme and of the dark one at once, whatever the theme is.
    readonly property bool tuned: Theme.accentId === "custom" && Theme.customAccent.a > 0
    property color tone: tuned ? Theme.tunedAccent.light : Theme.selectedAccent.light
    property color bright: tuned ? Theme.tunedAccent.dark : Theme.selectedAccent.dark
    // How much of the pixels are drawn. Less when the graphics card, or the processor in its place, is too slow.
    property real detail: 1

    // A wave over the desktop brought it.
    signal arrived()
    // It covered everything, and then it went away.
    signal covered()
    signal gone()

    function rise() {
        if (still) {
            level = 0
        } else {
            rising.restart()
        }
    }
    // The person was using the desktop: it covers that first.
    function arrive() {
        if (still) {
            level = 0
            arrived()
        } else {
            air = 0
            arriving.restart()
        }
    }
    // Takes everything with it.
    function leave() {
        if (still) {
            covered()
            gone()
        } else {
            rising.stop()
            arriving.stop()
            leaving.restart()
        }
    }

    Behavior on night {
        enabled: !root.still
        NumberAnimation { duration: Theme.welcomeSkyDuration; easing.type: Easing.InOutSine }
    }
    Behavior on tone {
        enabled: !root.still
        ColorAnimation { duration: Theme.welcomeSkyDuration }
    }
    Behavior on bright {
        enabled: !root.still
        ColorAnimation { duration: Theme.welcomeSkyDuration }
    }
    Behavior on sun {
        enabled: !root.still
        PropertyAnimation { duration: Theme.welcomeSunDuration; easing.type: Easing.InOutSine }
    }

    // The bar and the dock are there before it, so the sky comes little by little over them.
    property ParallelAnimation rising: ParallelAnimation {
        NumberAnimation {
            target: root
            property: "air"
            from: 0
            to: 1
            duration: Theme.wideDuration
            easing.type: Easing.InOutSine
        }
        NumberAnimation {
            target: root
            property: "level"
            from: -.4
            to: 0
            duration: Theme.welcomeTideDuration
            easing.type: Easing.OutCubic
        }
    }
    property SequentialAnimation arriving: SequentialAnimation {
        NumberAnimation {
            target: root
            property: "level"
            from: -.55
            to: 1
            duration: Theme.welcomeTideDuration * .8
            easing.type: Easing.InOutQuad
        }
        ScriptAction {
            script: {
                root.air = 1
                root.arrived()
            }
        }
        NumberAnimation {
            target: root
            property: "level"
            to: 0
            duration: Theme.welcomeTideDuration
            easing.type: Easing.InOutQuad
        }
    }
    property SequentialAnimation leaving: SequentialAnimation {
        NumberAnimation {
            target: root
            property: "level"
            to: 1
            duration: Theme.welcomeTideDuration * .6
            easing.type: Easing.InOutQuad
        }
        ScriptAction {
            script: {
                root.air = 0
                root.covered()
            }
        }
        NumberAnimation {
            target: root
            property: "level"
            to: -.55
            duration: Theme.welcomeTideDuration
            easing.type: Easing.InOutQuad
        }
        ScriptAction { script: root.gone() }
    }
    property FrameAnimation movement: FrameAnimation {
        property int slow: 0

        running: !root.still
        onTriggered: {
            // After a stop, the sea goes on from where it was.
            root.phase += Math.min(frameTime, .1)
            // Slower than 25 pictures in a second, for a third of one. A monitor of 30 Hz is not slow.
            slow = frameTime > .04 ? slow + 1 : Math.max(0, slow - 1)
            if (slow > 8 && root.detail > .3) {
                slow = 0
                root.detail *= .6
            }
        }
    }
}
