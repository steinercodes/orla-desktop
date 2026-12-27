import QtQuick

// The shadow of a picture or of a text, in its shape: filter: drop-shadow() and text-shadow of CSS, in the terms of
// Theme.shadow2. Those of a rectangle are LayeredShadow and OuterShadow, which cost less.
ShaderEffect {
    id: root

    // An Image, or a ShaderEffectSource of something else. This one has the place and the size of it.
    required property Item source
    property var layers: []

    readonly property var first: layers[0] ?? null
    readonly property var second: layers[1] ?? null
    readonly property vector2d extent: Qt.vector2d(parent.width, parent.height)
    readonly property color near: first?.color ?? "transparent"
    readonly property color far: second?.color ?? "transparent"
    readonly property vector2d nearForm: Qt.vector2d(first?.y ?? 0, (first?.blur ?? 0) / 2)
    readonly property vector2d farForm: Qt.vector2d(second?.y ?? 0, (second?.blur ?? 0) / 2)
    readonly property real room: Math.ceil(Math.max(0, ...layers.map(layer => layer.y + layer.blur * 1.2)))

    visible: layers.length > 0 && GraphicsInfo.api !== GraphicsInfo.Software
    anchors.fill: parent
    anchors.margins: -room
    fragmentShader: Qt.resolvedUrl("shaders/soft_shade.frag.qsb")
}
