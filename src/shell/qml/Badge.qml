import QtQuick
import Orla

// How many notices nobody read: .bdg of design/orla-kit.css, also in the bar. Its button says it in words.
Rectangle {
    id: root

    required property int count

    visible: count > 0
    implicitWidth: Math.max(Theme.badgeSize, number.implicitWidth + 2 * Theme.badgePadding)
    implicitHeight: Math.max(Theme.badgeSize, number.implicitHeight)
    radius: Theme.badgeRadius
    color: Theme.accent
    Accessible.ignored: true

    Label {
        id: number

        anchors.centerIn: parent
        text: root.count
        size: Theme.badgeTextSize
        weight: 700
        leading: 1
        color: Theme.accentInk
        tabularDigits: true
        Accessible.ignored: true
    }
}
