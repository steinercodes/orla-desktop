import QtQuick
import QtQuick.Templates as T
import Orla

// The clock on the desktop, which opens the application: .wgt in design/Main.dc.html.
T.AbstractButton {
    id: root

    required property string time
    required property string weekday
    required property string date

    implicitWidth: Theme.widgetWidth
    implicitHeight: column.height + 2 * Theme.widgetVerticalPadding
    focusPolicy: Qt.NoFocus
    Accessible.name: qsTr("%1. %2, %3").arg(time).arg(weekday).arg(date)

    background: Glass {
        radius: Theme.widgetRadius
    }
    Column {
        id: column

        x: Theme.widgetPadding
        y: Theme.widgetVerticalPadding

        // "2:05 PM" takes two lines.
        Label {
            width: root.implicitWidth - 2 * Theme.widgetPadding
            wrapMode: Text.WordWrap
            text: root.time
            size: Theme.widgetClockSize
            weight: 300
            leading: 1
            letterSpacing: -.035
            tabularDigits: true
            Accessible.ignored: true
        }
        Item {
            width: 1
            height: Theme.widgetClockGap
        }
        Label {
            text: root.weekday
            weight: 600
            Accessible.ignored: true
        }
        Label {
            text: root.date
            size: Theme.f1
            color: Theme.ink2
            Accessible.ignored: true
        }
    }
}
