import QtQuick

// A shadow such as Theme.shadow2 around a translucent surface, and only around: LayeredShadow is also behind it, where
// it would show through.
ShaderEffect {
    id: root

    property var layers: []
    property real radius: 0
    // 1 when the shadow also has to be behind the surface.
    property real behind: 0

    readonly property var first: layers[0] ?? null
    readonly property var second: layers[1] ?? null
    readonly property vector2d extent: Qt.vector2d(parent.width, parent.height)
    // Colors with their opacity already applied, as the scene draws them.
    readonly property color near: first?.color ?? "transparent"
    readonly property color far: second?.color ?? "transparent"
    readonly property vector2d nearForm: Qt.vector2d(first?.y ?? 0, (first?.blur ?? 0) / 2)
    readonly property vector2d farForm: Qt.vector2d(second?.y ?? 0, (second?.blur ?? 0) / 2)
    readonly property real room: Math.ceil(Math.max(0, ...layers.map(layer => layer.y + layer.blur * 1.5)))

    visible: layers.length > 0 && GraphicsInfo.api !== GraphicsInfo.Software
    anchors.fill: parent
    anchors.margins: -room
    fragmentShader: Qt.resolvedUrl("shaders/outer_shadow.frag.qsb")
}
