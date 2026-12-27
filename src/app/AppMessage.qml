import QtQuick
import Orla

// A short text at the bottom of a window, for something that has just happened: .flash of design/orla-kit.css.
Rectangle {
    id: root

    function say(text) {
        words.text = text
        visible = true
        appear.restart()
        // Long enough to read it, as in the prototype.
        leave.interval = Math.max(1700, text.length * 70)
        leave.restart()
        words.Accessible.announce(text, Accessible.Polite)
    }

    anchors.horizontalCenter: parent?.horizontalCenter
    y: (parent?.height ?? 0) - height - Theme.messageGap
    width: Math.min(words.implicitWidth, (parent?.width ?? 0) - 2 * (Theme.screenMargin + Theme.messagePadding)) + 2 * Theme.messagePadding
    height: words.height + 2 * Theme.messageVerticalPadding
    visible: false
    radius: Theme.messageRadius
    color: Qt.tint(Theme.sheet, Theme.denserFrame(Theme.menuDensity))

    OuterShadow {
        z: -1
        layers: Theme.shadow2
        radius: root.radius
    }
    InnerLine { border.color: Theme.highContrast ? Theme.controlLine : Theme.rim }
    Label {
        id: words

        x: Theme.messagePadding
        y: Theme.messageVerticalPadding
        width: parent.width - 2 * x
        weight: 550
        wrapMode: Text.Wrap
        Accessible.role: Accessible.AlertMessage
    }
    PopAnimation {
        id: appear

        target: root
    }
    Timer {
        id: leave

        onTriggered: root.visible = false
    }
}
