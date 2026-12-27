import QtQuick
import Orla
import Orla.Portal
import Orla.Surfaces

// Covers the monitor above every window, so that no application can put anything over the question: .veil of
// design/orla-kit.css.
Window {
    id: root

    required property ConsentQueue consent
    required property Choices choices

    function refresh() {
        if (!consent.active) {
            hide()
            return
        }
        if (!visible) {
            layer.output = choices.place()
            show()
            rise.restart()
        }
        requestActivate()
        dialog.begin()
    }

    title: qsTr("Question")
    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false
    // The compositor closed it, because its monitor went away. An application still waits for the answer.
    onVisibleChanged: {
        if (!visible && consent.active) {
            again.restart()
        }
    }

    Connections {
        target: root.consent
        function onCurrentChanged() { root.refresh() }
    }
    Timer {
        id: again

        interval: 250
        onTriggered: {
            if (!root.visible) {
                root.refresh()
            }
        }
    }
    FocusKeeper { window: root }
    LayerSurface {
        id: layer

        window: root
        output: ""
        role: "dock"
        layer: LayerSurface.Overlay
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        keyboard: LayerSurface.Always
    }
    WindowShape {
        window: root
        input: [Qt.rect(0, 0, root.width, root.height)]
        glass: []
        radius: 0
        blurred: false
    }
    Rectangle {
        anchors.fill: parent
        color: Theme.dialogVeil

        NumberAnimation on opacity {
            id: rise

            from: Theme.motionEnabled ? 0 : 1
            to: 1
            duration: Theme.quickDuration
        }
    }
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
        onPressed: root.consent.dismiss()
    }
    ConsentDialog {
        id: dialog

        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.width - 2 * Theme.dialogMargin)
        maximumHeight: root.height - 2 * Theme.dialogMargin
        focus: true
        consent: root.consent
        choices: root.choices
    }
}
