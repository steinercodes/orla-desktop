import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Shell

// A window in the overview, of which the compositor draws the picture: .ov of design/orla-kit.css. Here is what is
// around it.
Item {
    id: root

    required property windowCell entry
    property bool dragged: false
    readonly property alias button: main

    signal chosen()
    signal closeRequested()
    signal menuRequested(point: point)

    x: Math.round(entry.area.x)
    y: Math.round(entry.area.y)
    width: Math.round(entry.area.width)
    height: Math.round(entry.area.height)

    HoverHandler {
        id: over

        cursorShape: root.dragged ? Qt.ClosedHandCursor : Qt.OpenHandCursor
    }
    T.AbstractButton {
        id: main

        anchors.fill: parent
        hoverEnabled: true
        focusPolicy: Qt.StrongFocus
        text: root.entry.title
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Go to %1").arg(text)
        onClicked: root.chosen()
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onDeletePressed: {
            if (root.entry.canClose) {
                root.closeRequested()
            }
        }
        Keys.onMenuPressed: {
            focusReason = Qt.TabFocusReason
            root.menuRequested(Qt.point(width / 2, height / 2))
        }

        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: eventPoint => root.menuRequested(eventPoint.position)
        }
        FocusRing {
            byKeyboard: main.visualFocus
            focused: main.activeFocus
            controlRadius: Theme.overviewWindowRadius
            line: Theme.overviewInk
        }
    }
    RoundButton {
        x: root.width + Theme.roundButtonOffset - width
        y: -Theme.roundButtonOffset
        visible: root.entry.canClose
        shown: over.hovered && !root.dragged
        text: qsTr("Close %1").arg(root.entry.title)
        onClicked: root.closeRequested()
    }
    // The shade of the title does not reach the window.
    Item {
        x: -Theme.textShadeRoom
        y: root.height
        width: root.width + 2 * Theme.textShadeRoom
        height: Theme.overviewTitleGap + title.height + Theme.textShadeRoom
        clip: true

        Row {
            id: title

            anchors.horizontalCenter: parent.horizontalCenter
            y: Theme.overviewTitleGap
            spacing: Theme.overviewTitleSpacing

            AppEntryIcon {
                anchors.verticalCenter: parent.verticalCenter
                entry: root.entry.application
                iconSize: Theme.iconSize
                symbolFill: Theme.overviewAddLitFill
                symbolColor: Theme.overviewInk
            }
            ShadedLabel {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, Math.max(0, root.width - Theme.iconSize - title.spacing))
                text: root.entry.title
                weight: 600
                elide: Text.ElideRight
                Accessible.ignored: true
            }
        }
    }
}
