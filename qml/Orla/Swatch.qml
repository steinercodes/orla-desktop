import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T

// .swatch in design/orla-kit.css: a color to choose. Its text is only the name for assistive programs, always needed.
T.AbstractButton {
    id: root

    property color tone: Theme.accent
    // In place of one color, all of them: it leads to the choice of any other.
    property bool anyColor: false
    property int size: Theme.swatchSize
    property color ringColor: Theme.accent
    property bool grows: true

    implicitWidth: size
    implicitHeight: size
    hoverEnabled: true
    scale: grows && hovered && enabled ? Theme.swatchLitScale : 1
    opacity: enabled ? 1 : Theme.disabledOpacity
    layer.enabled: !enabled
    Accessible.role: Accessible.RadioButton
    Accessible.name: text
    Accessible.checkable: true
    // The button writes over it when an assistive program starts.
    Accessible.onCheckableChanged: Accessible.checkable = true
    Accessible.checked: checked
    Accessible.onPressAction: click()
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

    Behavior on scale {
        enabled: Theme.motionEnabled
        NumberAnimation { duration: Theme.swatchDuration }
    }

    background: Rectangle {
        radius: height / 2
        color: root.anyColor ? "transparent" : root.tone

        Shape {
            anchors.fill: parent
            visible: root.anyColor
            preferredRendererType: Theme.shapeRenderer

            ShapePath {
                strokeWidth: -1
                fillGradient: ConicalGradient {
                    centerX: root.width / 2
                    centerY: root.height / 2
                    // CSS starts at the top and goes to the right, and this one starts at the right and goes to the left.
                    angle: 90

                    GradientStop { position: 0; color: Theme.anyColor[6] }
                    GradientStop { position: 1 / 6; color: Theme.anyColor[5] }
                    GradientStop { position: 2 / 6; color: Theme.anyColor[4] }
                    GradientStop { position: 3 / 6; color: Theme.anyColor[3] }
                    GradientStop { position: 4 / 6; color: Theme.anyColor[2] }
                    GradientStop { position: 5 / 6; color: Theme.anyColor[1] }
                    GradientStop { position: 1; color: Theme.anyColor[0] }
                }
                PathAngleArc {
                    centerX: root.width / 2
                    centerY: root.height / 2
                    radiusX: root.width / 2
                    radiusY: root.height / 2
                    sweepAngle: 360
                }
            }
        }
        Rectangle {
            readonly property int reach: Theme.swatchRingGap + Theme.swatchRingWidth

            anchors.fill: parent
            anchors.margins: -reach
            visible: root.checked
            radius: height / 2
            color: "transparent"
            border.width: Theme.swatchRingWidth
            border.color: root.ringColor
        }
        FocusRing {
            byKeyboard: root.visualFocus
            focused: root.activeFocus
            controlRadius: height / 2
            // Around the ring of the chosen one, which has the same color.
            anchors.margins: -margin - (root.checked ? Theme.swatchRingGap + Theme.swatchRingWidth : 0)
        }
    }
}
