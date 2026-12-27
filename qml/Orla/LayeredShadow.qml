pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects

// The layers of a box-shadow around a rectangle, such as Theme.shadow1: up to two, as in every shadow of the design.
// Not drawn when Qt has no shaders, as in the software renderer.
Item {
    id: root

    property var layers: []
    property real radius: 0
    // Once created, the shadows stay and only change. Qt 6.12 does not free all the memory of a destroyed one.
    property bool used: false

    function updateUse() {
        used = used || (layers.length > 0 && GraphicsInfo.api !== GraphicsInfo.Software
            && GraphicsInfo.shaderType !== GraphicsInfo.UnknownShadingLanguage)
    }

    component ShadowLayer: RectangularShadow {
        property var values: null

        anchors.fill: parent
        visible: values !== null
        radius: root.radius
        offset.y: values?.y ?? 0
        blur: values?.blur ?? 0
        color: values?.color ?? "transparent"
    }

    anchors.fill: parent
    GraphicsInfo.onApiChanged: updateUse()
    GraphicsInfo.onShaderTypeChanged: updateUse()
    onLayersChanged: updateUse()
    Component.onCompleted: updateUse()

    Loader {
        anchors.fill: parent
        active: root.used
        sourceComponent: Item {
            ShadowLayer { values: root.layers[0] ?? null }
            ShadowLayer { values: root.layers[1] ?? null }
        }
    }
}
