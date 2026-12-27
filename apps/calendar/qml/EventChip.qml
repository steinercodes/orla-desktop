import QtQuick
import Orla
import Orla.Calendar

// Something of a day, in its cell. The pointer takes an event of the person to another day.
Rectangle {
    id: root

    required property agendaItem entry
    readonly property string time: Agenda.today !== "" ? Agenda.timeOf(entry) : ""
    readonly property color tone: Theme.accentColor(entry.color)
    readonly property real exactHeight: words.exactHeight + 2 * Theme.planItemVerticalPadding

    height: Math.round(exactHeight)
    radius: Theme.planItemRadius
    color: Qt.tint(Theme.sheet, Qt.alpha(tone, Theme.planItemDensity))

    Label {
        id: words

        x: Theme.planItemPadding
        y: Theme.planItemVerticalPadding
        width: parent.width - 2 * x
        text: [root.time, root.entry.title].filter(Boolean).join(" ")
        size: Theme.f0
        weight: 550
        leading: Theme.planItemLeading
        color: Theme.highContrast ? Theme.ink : Qt.tint(root.tone, Qt.alpha(Theme.ink, Theme.planItemInk))
        elide: Text.ElideRight
        Accessible.ignored: true
    }
}
