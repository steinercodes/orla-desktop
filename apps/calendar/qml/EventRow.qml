import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Calendar

// Something of the chosen day: .nav with two lines in design/Calendario.dc.html. A holiday cannot be changed.
T.AbstractButton {
    id: root

    required property agendaItem entry
    readonly property string time: Agenda.today !== "" ? Agenda.timeOf(entry) : ""
    readonly property string when: entry.holiday ? qsTr("Holiday") : time || qsTr("All day")
    readonly property real exactHeight: Math.max(Theme.planRowHeight, words.exactHeight + 2 * Theme.planRowVerticalPadding)

    height: Math.round(exactHeight)
    hoverEnabled: !entry.holiday
    focusPolicy: entry.holiday ? Qt.NoFocus : Qt.StrongFocus
    text: entry.title
    Accessible.role: entry.holiday ? Accessible.StaticText : Accessible.Button
    Accessible.readOnly: entry.holiday // Else Qt keeps it from another entry of the same row.
    Accessible.name: [text, when].join(", ")
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    background: Rectangle {
        radius: Theme.sideItemRadius
        color: root.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

        Behavior on color {
            enabled: Theme.motionEnabled
            ColorTransition {}
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: Theme.sideItemRadius
        }
    }
    Rectangle {
        x: Theme.planRowPadding
        y: Math.round((parent.height - height) / 2)
        width: Theme.dotSize
        height: width
        radius: width / 2
        color: Theme.accentColor(root.entry.color)
    }
    TextColumn {
        id: words

        x: Theme.planRowPadding + Theme.dotSize + Theme.sideItemGap
        y: Theme.planRowVerticalPadding
        width: parent.width - x - Theme.planRowPadding

        Label {
            width: parent.width
            text: root.entry.title
            weight: 550
            leading: Theme.planItemLeading
            wrapMode: Text.Wrap
            Accessible.ignored: true
        }
        Label {
            width: parent.width
            text: root.when
            size: Theme.f1
            // In a line of the usual text.
            leading: Theme.pageLeading * Theme.f2 / Theme.f1
            color: Theme.ink3
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }
}
