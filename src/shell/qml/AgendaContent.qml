pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Calendar

// "A seguir", on the desktop, which opens the calendar: .wgt in design/Main.dc.html.
T.AbstractButton {
    id: root

    readonly property list<agendaItem> all: Agenda.today !== "" ? Agenda.upcoming(3) : []

    implicitWidth: Theme.widgetWidth
    implicitHeight: column.implicitHeight + 2 * Theme.widgetVerticalPadding
    focusPolicy: Qt.NoFocus
    Accessible.name: [title.text, ...(all.length > 0 ? all.map(item => [item.title, Agenda.when(item)].join(", ")) : [nothing.text])].join(". ")

    background: Glass {
        radius: Theme.widgetRadius
    }
    TextColumn {
        id: column

        x: Theme.widgetPadding
        y: Theme.widgetVerticalPadding
        width: parent.width - 2 * x
        spacing: Theme.agendaGap

        Label {
            id: title

            text: qsTr("Next")
            weight: 600
            Accessible.ignored: true
        }
        Repeater {
            model: root.all

            Item {
                id: line

                required property agendaItem modelData

                readonly property real exactHeight: words.exactHeight

                width: column.width
                height: words.height

                Rectangle {
                    y: Theme.agendaMarkTop
                    width: Theme.dotSize
                    height: width
                    radius: width / 2
                    color: Theme.accentColor(line.modelData.color)
                }
                TextColumn {
                    id: words

                    x: Theme.dotSize + Theme.agendaGap
                    width: parent.width - x

                    Label {
                        width: parent.width
                        text: line.modelData.title
                        leading: Theme.noticeTitleLeading
                        wrapMode: Text.Wrap
                        Accessible.ignored: true
                    }
                    Label {
                        width: parent.width
                        text: Agenda.today !== "" ? Agenda.when(line.modelData) : ""
                        size: Theme.f1
                        // In a line of the usual text.
                        leading: Theme.pageLeading * Theme.f2 / Theme.f1
                        color: Theme.ink2
                        elide: Text.ElideRight
                        Accessible.ignored: true
                    }
                }
            }
        }
        // The prototype leaves this empty.
        Label {
            id: nothing

            visible: root.all.length === 0
            width: parent.width
            text: qsTr("Nothing in the next months")
            size: Theme.f1
            color: Theme.ink2
            wrapMode: Text.Wrap
            Accessible.ignored: true
        }
    }
}
