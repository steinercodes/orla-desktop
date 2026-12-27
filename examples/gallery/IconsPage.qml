pragma ComponentBehavior: Bound
import QtQuick
import Orla

Page {
    title: qsTr("Icons")
    note: qsTr("Applications, types of file and symbols of the interface")

    Flow {
        width: parent.width
        spacing: 14

        Repeater {
            model: ["launcher", "files", "browser", "notes", "gallery", "player", "calendar", "calc", "clock", "notices",
                "terminal", "settings", "trash", "trash-full", "f-folder", "f-text", "f-image", "f-audio", "f-video"]

            AppIcon {
                required property string modelData
                name: modelData
            }
        }
    }
    Flow {
        width: parent.width
        spacing: 16

        Repeater {
            model: Object.keys(IconPaths.paths)

            Icon {
                required property string modelData
                name: modelData
            }
        }
    }
}
