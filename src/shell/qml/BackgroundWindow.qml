pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects
import Orla
import Orla.Files
import Orla.Settings
import Orla.Shell
import Orla.Surfaces

// The wallpaper of a monitor, behind everything, and the files of the desktop on the primary one.
Window {
    id: root

    required property string output
    required property MenuWindow menu
    required property MenuLists lists
    required property FileWorks works
    required property screenLayout metrics
    required property bool primary
    readonly property DesktopIcons icons: maker.item as DesktopIcons

    title: qsTr("Desktop")
    color: "transparent"
    flags: Qt.FramelessWindowHint
    visible: surface.ready

    LayerSurface {
        id: surface

        window: root
        output: root.output
        role: "desktop"
        layer: LayerSurface.Background
        edges: Qt.TopEdge | Qt.BottomEdge | Qt.LeftEdge | Qt.RightEdge
        // When a person clicks here or shows the desktop.
        keyboard: root.icons !== null ? LayerSurface.OnDemand : LayerSurface.Never
    }
    Wallpaper {
        id: wallpaper

        anchors.fill: parent
        wallpaper: Wallpapers.ofDesktop(Shell.currentDesktop)
        fit: Desktop.wallpaperFit
        blur: Desktop.wallpaperBlur
        dim: Desktop.wallpaperDim

        TapHandler {
            acceptedButtons: Qt.RightButton
            enabled: root.icons === null
            onTapped: eventPoint => root.menu.openAt(root, eventPoint.position, root.lists.ofBackground(root), "", null)
        }
    }
    Loader {
        id: maker

        anchors.fill: parent
        active: root.primary && Desktop.arrangement.desktopIcons && Places.folder("desktop").toString() !== ""
        focus: true
        enabled: !Overview.open
        opacity: Overview.open ? 0 : 1
        visible: opacity > 0

        Behavior on opacity {
            enabled: Theme.motionEnabled
            NumberAnimation {
                duration: Theme.fadeDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.standardCurve
            }
        }
        sourceComponent: DesktopIcons {
            focus: true
            metrics: root.metrics
            onOpened: entries => root.works.open(entries, root)
            onMenuWanted: (entries, x, y, byKeyboard) => root.menu.openAt(root, Qt.point(x, y),
                entries.length > 0 ? root.works.ofEntries(entries, root) : root.lists.ofBackground(root), "", byKeyboard ? this : null)
            onPutWanted: (files, folder, action) => Errands.put(files, folder, action)
            onRenamed: (file, name) => FileOperations.rename(file, name)
            onFolderWanted: root.works.openPlace(folder, root)
            Keys.onPressed: event => event.accepted = root.works.press(event, root)
        }
    }
    // Behind the overview, blurred and darker. Here and not in a window over this one: nothing else has to be blurred,
    // so it also works without the glass. Made at the first use, and then kept: Qt 6.12 does not free all the memory of
    // a destroyed one.
    Loader {
        id: veil

        anchors.fill: parent
        active: false
        opacity: Overview.open ? 1 : 0
        visible: opacity > 0

        Behavior on opacity {
            enabled: Theme.motionEnabled
            NumberAnimation {
                duration: Theme.fadeDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.standardCurve
            }
        }
        sourceComponent: Item {
            MultiEffect {
                anchors.fill: parent
                source: wallpaper
                autoPaddingEnabled: false
                blurEnabled: true
                // As in Wallpaper.qml.
                blurMax: 64
                blurMultiplier: 1
                blur: Theme.overviewBlur / 40
            }
            Rectangle {
                anchors.fill: parent
                color: Theme.overviewVeil
            }
        }
        Connections {
            target: Overview
            function onRequestedChanged() { veil.active = true }
        }
    }
}
