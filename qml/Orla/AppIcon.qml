import QtQuick
import QtQuick.Window

// Application, trash and file type icons of design/img, by file name: AppIcon { name: "files"; iconSize: 48 }
Image {
    id: root

    property string name: ""
    property real iconSize: 48
    // The design has a short name for this one, which is otherwise that of its program.
    readonly property string file: name === "calculator" ? "calc" : name

    width: iconSize
    height: iconSize
    source: file === "" ? "" : Qt.resolvedUrl("icons/" + file + ".svg")
    // Drawn for the real pixels of the screen. A fractional scale is rounded up and then reduced smoothly.
    sourceSize: Qt.size(Math.ceil(iconSize * Screen.devicePixelRatio), Math.ceil(iconSize * Screen.devicePixelRatio))
    fillMode: Image.PreserveAspectFit
    smooth: true
    mipmap: true
    Accessible.ignored: true
}
