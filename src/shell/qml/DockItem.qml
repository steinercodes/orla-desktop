import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Shell

// An icon of the dock with its mark and its tip, or a window with its name: .dk of design/orla-kit.css.
T.AbstractButton {
    id: root

    property appEntry entry
    // Of the screen: "bottom", "top", "left" or "right".
    required property string side
    required property real iconSize
    // When it is a window with its name.
    property real windowWidth: Theme.labelledItemWidth
    // From 1 to 1.3, near the pointer.
    property real magnification: 1
    property alias picture: slot.data
    property bool marked: entry.windows.length > 0
    property bool current: entry.active
    readonly property bool labelled: entry.labelled
    readonly property bool vertical: side === "left" || side === "right"
    // Where it starts along the edge of the screen, and how long that edge is, for a name at one of the ends.
    property real place: 0
    property real edgeLength: Infinity
    // The widest that a name may be. Some are the title of a window.
    property real tipLimit: Infinity
    readonly property real tipWidth: labelled ? 0 : Math.min(tipLimit, Math.ceil(tip.implicitWidth) + 2 * Theme.tipPadding)

    implicitWidth: labelled ? windowWidth : iconSize * magnification
    implicitHeight: iconSize * magnification
    hoverEnabled: true
    opacity: entry.available || entry.id === "" ? 1 : Theme.disabledOpacity
    text: entry.name
    Accessible.role: Accessible.Button
    Accessible.name: text
    Accessible.description: current ? qsTr("In use") : entry.windows.length > 1 ? qsTr("%n open window(s)", "", entry.windows.length)
        : marked ? qsTr("Open") : ""

    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    // It jumps when its first window arrives.
    onMarkedChanged: {
        if (marked && !labelled && Theme.motionEnabled) {
            hop.restart()
        }
    }

    Behavior on implicitWidth {
        enabled: Theme.motionEnabled && !root.labelled
        NumberAnimation { duration: Theme.dockSizeDuration; easing.type: Easing.OutQuad }
    }
    Behavior on implicitHeight {
        enabled: Theme.motionEnabled && !root.labelled
        NumberAnimation { duration: Theme.dockSizeDuration; easing.type: Easing.OutQuad }
    }

    background: Item {
        Rectangle {
            anchors.fill: parent
            visible: root.labelled
            radius: Theme.sheetRadius + 1
            color: root.current ? Theme.sheet : root.hovered ? Theme.fill2 : Theme.fill
            clip: true

            Rectangle {
                visible: root.current
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                anchors.leftMargin: parent.radius / 2
                anchors.rightMargin: parent.radius / 2
                height: Theme.tideThickness
                color: Theme.accent
            }
            InnerLine { visible: root.current }
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: root.labelled ? Theme.sheetRadius + 1 : Theme.dockItemRadius
        }
    }
    contentItem: Item {
        Item {
            id: slot

            readonly property real size: root.labelled ? root.iconSize * Theme.labelledIconScale : root.width

            x: root.labelled ? Theme.labelledItemStart : 0
            anchors.verticalCenter: parent.verticalCenter
            width: size
            height: size
            scale: root.down ? Theme.pressedIconScale : 1

            Behavior on scale {
                enabled: Theme.motionEnabled
                NumberAnimation { duration: Theme.popDuration }
            }
        }
        Label {
            visible: root.labelled
            anchors.verticalCenter: parent.verticalCenter
            x: slot.x + slot.width + Theme.labelledItemGap
            width: root.width - x - Theme.labelledItemEnd
            text: root.entry.name
            size: Theme.f1
            weight: 550
            elide: Text.ElideRight
            Accessible.ignored: true
        }
    }

    // The mark of an open application.
    Rectangle {
        property real extent: root.current ? Theme.activeTideWidth : Theme.tideWidth
        readonly property int away: -Theme.tideOffset

        visible: !root.labelled && root.marked
        opacity: root.current ? 1 : Theme.tideOpacity
        radius: Theme.tideRadius
        color: root.current ? Theme.accent : Theme.ink2
        width: root.vertical ? Theme.tideThickness : extent
        height: root.vertical ? extent : Theme.tideThickness
        x: root.side === "left" ? away : root.side === "right" ? root.width - away - width : (root.width - width) / 2
        y: root.side === "top" ? away : root.side === "bottom" ? root.height - away - height : (root.height - height) / 2

        Behavior on extent {
            enabled: Theme.motionEnabled
            NumberAnimation {
                duration: Theme.tideDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easingCurve
            }
        }
    }
    // The name, away from the edge of the screen.
    Rectangle {
        readonly property bool shown: root.hovered || root.visualFocus

        visible: opacity > 0
        opacity: shown && !root.labelled ? 1 : 0
        width: root.tipWidth
        height: tip.implicitHeight + 2 * Theme.tipVerticalPadding
        radius: Theme.tipRadius
        color: Theme.raised
        x: root.side === "left" ? root.width + Theme.tipGap : root.side === "right" ? -width - Theme.tipGap
            : Math.round(Math.max(Theme.dockMargin, Math.min(root.edgeLength - width - Theme.dockMargin,
                root.place + (root.width - width) / 2)) - root.place)
        y: root.side === "top" ? root.height + Theme.tipGap : root.side === "bottom" ? -height - Theme.tipGap : Math.round((root.height - height) / 2)

        Behavior on opacity {
            enabled: Theme.motionEnabled
            NumberAnimation { duration: Theme.quickDuration }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            radius: parent.radius + 1
            color: "transparent"
            border.color: Theme.highContrast ? Theme.controlLine : Theme.rim
        }
        LayeredShadow {
            z: -1
            layers: Theme.shadow1
            radius: parent.radius
        }
        Label {
            id: tip

            x: Theme.tipPadding
            y: Theme.tipVerticalPadding
            width: parent.width - 2 * Theme.tipPadding
            elide: Text.ElideRight
            text: root.text
            size: Theme.f1
            weight: 550
            Accessible.ignored: true
        }
    }

    transform: Translate { id: jump }

    SequentialAnimation {
        id: hop

        NumberAnimation { target: jump; property: "y"; to: -Theme.hopHeight; duration: Theme.hopDuration * Theme.hopPeak; easing.type: Easing.OutQuad }
        NumberAnimation { target: jump; property: "y"; to: 0; duration: Theme.hopDuration * (1 - Theme.hopPeak); easing.type: Easing.InOutQuad }
    }
}
