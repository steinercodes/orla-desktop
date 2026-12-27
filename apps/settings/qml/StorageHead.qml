pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files
import Orla.Services

// How much the files take, by kind: .set of the section "store" in design/Ajustes.dc.html.
Rectangle {
    id: root

    readonly property var parts: [
        { name: qsTr("Images"), bytes: Storage.images, color: Theme.imageKind },
        { name: qsTr("Texts"), bytes: Storage.texts, color: Theme.textKind },
        { name: qsTr("Music"), bytes: Storage.music, color: Theme.musicKind },
        { name: qsTr("Videos"), bytes: Storage.videos, color: Theme.videoKind },
        // The prototype only has the four kinds of file above.
        { name: qsTr("Others"), bytes: Storage.others, color: Theme.ink3 }
    ].filter(part => part.bytes > 0)
    // It only reads the folder while a person can see this.
    readonly property bool shown: visible && Window.window !== null && Window.visibility !== Window.Hidden && Window.visibility !== Window.Minimized

    // The space under each line of names is only between two of them.
    implicitHeight: (names.height > 0 ? names.y + names.height - Theme.storageNameLineGap : bar.y + bar.height) + Theme.storagePadding
    radius: Theme.groupRadius
    color: Theme.fill
    onShownChanged: {
        if (shown) {
            Storage.measure()
            Discs.measure()
        } else {
            Storage.stop()
        }
    }
    Component.onDestruction: Storage.stop()

    // The trash, which gives its space back.
    Connections {
        target: FileOperations
        function onErased() { Storage.look() }
    }

    Label {
        id: amount

        x: Theme.storagePadding
        y: Theme.storagePadding
        text: Storage.text(Storage.bytes)
        size: Theme.f5
        weight: 650
        letterSpacing: -.02
        tabularDigits: true
        Accessible.name: qsTr("%1 in files").arg(text)
    }
    Label {
        x: amount.x + amount.width + Theme.storageWordGap
        y: amount.y + amount.baselineOffset - baselineOffset
        text: qsTr("in files")
        color: Theme.ink2
        Accessible.ignored: true
    }
    Spinner {
        visible: Storage.measuring
        x: parent.width - width - Theme.storagePadding
        anchors.verticalCenter: amount.verticalCenter
    }
    Row {
        id: bar

        readonly property real room: width - spacing * Math.max(0, root.parts.length - 1)

        x: Theme.storagePadding
        y: amount.y + amount.height + Theme.storageBarTop
        width: parent.width - 2 * x
        height: Theme.storageBarHeight
        spacing: Theme.storageBarSpacing

        Repeater {
            model: root.parts

            Rectangle {
                required property var modelData
                required property int index

                // Each one has at least this, and they share the rest by their bytes, as "flex: BYTES 1 5px".
                width: Theme.storageBarLeast + (bar.room - Theme.storageBarLeast * root.parts.length) * modelData.bytes / Math.max(1, Storage.bytes)
                height: bar.height
                color: modelData.color
                topLeftRadius: index === 0 ? Theme.storageBarHeight / 2 : 0
                bottomLeftRadius: topLeftRadius
                topRightRadius: index === root.parts.length - 1 ? Theme.storageBarHeight / 2 : 0
                bottomRightRadius: topRightRadius
            }
        }
    }
    Flow {
        id: names

        x: Theme.storagePadding
        y: bar.y + bar.height + Theme.storageNamesTop
        width: parent.width - 2 * x
        spacing: 0

        Repeater {
            model: root.parts

            Item {
                id: part

                required property var modelData

                width: line.width + Theme.storageNameSpacing
                height: line.height + Theme.storageNameLineGap

                Row {
                    id: line

                    spacing: Theme.storageNameGap

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: Theme.dotSize
                        height: Theme.dotSize
                        radius: width / 2
                        color: part.modelData.color
                    }
                    Label { text: part.modelData.name }
                    Label {
                        text: Storage.text(part.modelData.bytes)
                        color: Theme.ink3
                        tabularDigits: true
                    }
                }
            }
        }
    }
}
