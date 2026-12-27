pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// What a file looks like: F.icon and F.src of design/orla-core.js. An image shows itself, and stays with its icon while
// there is no picture of it, or when it is damaged.
Item {
    id: root

    required property fileEntry entry
    property real iconSize: Theme.fileIconSize
    // Of the picture of an image.
    property real pictureWidth: Theme.filePictureWidth
    property real pictureHeight: Theme.filePictureHeight
    // Alone in its place, a picture keeps its shape, and only then.
    property bool whole: false
    // Over a picture, with a shadow of its own.
    property bool floats: false
    // Only what tells the type, also for an image.
    property bool plain: false

    readonly property bool isImage: !plain && entry.kind === "image" && entry.url.toString().startsWith("file:")
    readonly property Photo photo: picture.item as Photo
    readonly property bool hasPicture: isImage && (photo?.isReady ?? false)
    readonly property bool isOwnApplication: entry.icon.startsWith("org.orla.")

    implicitWidth: hasPicture ? photo.width : iconSize
    implicitHeight: hasPicture ? photo.height : iconSize
    Accessible.ignored: true

    component Photo: Rectangle {
        id: shape

        required property string source
        required property bool whole
        required property real mostWidth
        required property real mostHeight
        required property bool floats
        readonly property bool isReady: image.status === Image.Ready
        readonly property real reduction: whole && image.implicitWidth > 0
            ? Math.min(mostWidth / image.implicitWidth, mostHeight / image.implicitHeight) : 1

        width: Math.round(whole ? image.implicitWidth * reduction : mostWidth)
        height: Math.round(whole ? image.implicitHeight * reduction : mostHeight)
        radius: Theme.filePictureRadius
        color: Theme.sheet

        OuterShadow {
            z: -1
            layers: Theme.shadow1
            radius: shape.radius
        }
        OuterShadow {
            z: -1
            visible: shape.floats
            layers: Theme.desktopIconShade
            radius: shape.radius
        }
        RoundedClip {
            anchors.fill: parent
            radius: shape.radius

            Image {
                id: image

                anchors.fill: parent
                asynchronous: true
                fillMode: Image.PreserveAspectCrop
                // In the pixels of the screen. A part of it is cut, so that the larger side counts.
                sourceSize: {
                    const side = Math.ceil(Math.max(shape.mostWidth, shape.mostHeight) * Screen.devicePixelRatio)
                    return Qt.size(side, side)
                }
                source: shape.source
            }
        }
        // As its line, which is around it.
        Rectangle {
            anchors.fill: parent
            anchors.margins: -1
            radius: shape.radius + 1
            color: "transparent"
            border.width: 1
            border.color: Theme.line
        }
    }

    component Shade: SoftShade {
        visible: root.floats && source !== null && GraphicsInfo.api !== GraphicsInfo.Software
        layers: Theme.desktopIconShade
    }

    AppIcon {
        id: own

        anchors.centerIn: parent
        visible: !root.hasPicture && root.entry.kind !== "application"
        // Those of the design. What it does not have looks like a text there too.
        name: root.entry.kind === "" ? "" : Places.placeOf(root.entry.url) === "trash" ? TrashCan.count > 0 ? "trash-full" : "trash" : ["folder", "image", "audio", "video"].includes(root.entry.kind) ? "f-" + root.entry.kind : "f-text"
        iconSize: root.iconSize

        Shade {
            z: -1
            source: own
        }
    }
    Loader {
        anchors.centerIn: parent
        active: root.entry.kind === "application" || item !== null
        visible: root.entry.kind === "application"
        sourceComponent: ApplicationIcon {
            id: application

            name: root.isOwnApplication ? "" : root.entry.icon
            ownName: root.isOwnApplication ? root.entry.icon.slice(9).toLowerCase() : ""
            iconSize: root.iconSize

            Shade {
                z: -1
                source: application.shownPicture
            }
        }
    }
    Loader {
        id: picture

        anchors.centerIn: parent
        active: root.isImage || item !== null
        visible: root.hasPicture
        sourceComponent: Photo {
            source: root.isImage ? "image://thumbnail/" + root.entry.modified.getTime() + "/" + encodeURIComponent(root.entry.path) : ""
            whole: root.whole
            mostWidth: root.pictureWidth
            mostHeight: root.pictureHeight
            floats: root.floats
        }
    }
    // A link, which the prototype does not have.
    Rectangle {
        visible: root.entry.link && root.entry.kind !== "application"
        x: root.width - width + Theme.linkMarkOut
        y: root.height - height + Theme.linkMarkOut
        width: Math.round(root.iconSize * Theme.linkMarkPart)
        height: width
        radius: width / 2
        color: Theme.raised
        border.width: 1
        border.color: Theme.line2

        Icon {
            anchors.centerIn: parent
            name: root.entry.broken ? "x" : "open"
            iconSize: Math.round(parent.width * .7)
            iconColor: root.entry.broken ? Theme.danger : Theme.ink2
        }
    }
}
