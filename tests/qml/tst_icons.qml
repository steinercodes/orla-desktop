import QtQuick
import QtTest
import Orla

TestCase {
    id: suite

    name: "Icons"
    when: windowShown
    width: 200
    height: 200
    visible: true

    readonly property var applications: ["browser", "calc", "calendar", "clock", "files", "gallery", "launcher", "notes",
        "notices", "player", "settings", "terminal", "trash", "trash-full"]
    readonly property var files: ["f-audio", "f-folder", "f-image", "f-text", "f-video"]

    // The waves of the icons are white, and would not be seen over the white window.
    Rectangle { anchors.fill: parent; color: "black" }

    Component { id: iconType; AppIcon {} }
    Component { id: symbolType; Icon {} }

    function test_everyIconLoads_data() {
        return applications.concat(files).map(name => ({ tag: name }))
    }

    function test_everyIconLoads(data) {
        const icon = createTemporaryObject(iconType, suite, { name: data.tag, iconSize: 48 })
        compare(icon.status, Image.Ready)
        compare(icon.width, 48)
        verify(icon.sourceSize.width >= 48)
    }

    function test_applicationIconsStayInsideTheirShape_data() {
        return applications.map(name => ({ tag: name }))
    }

    // The waves are cut by the rounded shape: the corners are empty. Qt ignores the cut of the original files.
    function test_applicationIconsStayInsideTheirShape(data) {
        createTemporaryObject(iconType, suite, { name: data.tag, iconSize: 128 })
        const picture = grabImage(suite)
        for (const [x, y] of [[4, 124], [124, 124], [4, 4], [124, 4]]) {
            compare(picture.pixel(x, y), picture.pixel(180, 180), `corner ${x}, ${y}`)
        }
    }

    // Three translucent lines on the paper: their color has eight digits in the original file, which Qt does not read.
    function test_notesIconHasItsLines() {
        createTemporaryObject(iconType, suite, { name: "notes", iconSize: 128 })
        const picture = grabImage(suite)
        compare(picture.pixel(64, 48), Qt.color("#ffffff"))
        verify(picture.blue(64, 58) < 240, picture.pixel(64, 58))
    }

    function test_unknownNameIsEmpty() {
        compare(createTemporaryObject(iconType, suite, {}).status, Image.Null)
        verify(createTemporaryObject(symbolType, suite, { name: "does-not-exist" }))
    }
}
