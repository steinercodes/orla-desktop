pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Surfaces

// A question over everything else of its monitor: .veil of design/orla-kit.css. The window that waits for what was asked
// may be of any program, so it does not belong to one of them.
Window {
    id: root

    // Where the person is.
    required property var place
    // The first ones go before the others.
    required property list<Question> questions
    // And the last ones, which belong to something else.
    property list<Question> others: []
    readonly property Question current: [...questions, ...others].find(question => question.asks) ?? null
    // The one on the screen. It stays there while the window closes.
    property Question shown: nothing

    function refresh() {
        if (!current) {
            hide()
            return
        }
        shown = current
        if (!visible) {
            layer.output = place()
            show()
            rise.restart()
        }
        requestActivate()
        content.begin()
    }

    title: qsTr("Question")
    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false
    onCurrentChanged: refresh()
    // The compositor closed it, because its monitor went away. Something still waits for the answer.
    onVisibleChanged: {
        if (!visible && current) {
            again.restart()
        }
    }

    Question { id: nothing }
    Connections {
        target: root.current
        function onRenewed() { root.refresh() }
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
        id: veil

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
        onPressed: root.shown.refused()
    }
    QuestionContent {
        id: content

        anchors.centerIn: parent
        width: Math.min(implicitWidth, root.width - 2 * Theme.dialogMargin)
        focus: true
        question: root.shown
    }
}
