pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.App
import Orla.Files

// One picture, on a dark ground in both themes: the view of design/Galeria.dc.html.
ContentSheet {
    id: root

    required property PictureList pictures
    required property bool narrow

    readonly property int row: pictures.current
    // The facts of the file may change while it is seen, and then its row does not.
    readonly property fileEntry entry: pictures.entry(pictures.selectedEntries.length > 0 ? row : -1)
    readonly property bool favorite: Pictures.marks >= 0 && Pictures.isFavorite(entry.url)
    // What comes with Orla stays where it is.
    readonly property bool isOwn: entry.url.toString().startsWith("file:")
    property bool playing: false
    readonly property PictureStage stage: scene
    // What the stage has.
    property fileEntry settled

    signal backWanted(byKeyboard: bool)
    signal starWanted()
    signal wallpaperWanted()
    signal trashWanted()
    // The place is one of the window.
    signal menuWanted(x: real, y: real, byKeyboard: bool)

    function step(by) {
        const count = pictures.count
        if (count > 1) {
            pictures.select((row + by + count) % count)
            // A step of the person gets the whole time too. Without a slideshow, this would begin one.
            if (rest.running) {
                rest.restart()
            }
        }
    }
    function play() {
        playing = !playing
    }
    function press(event) {
        const isShift = event.modifiers & Qt.ShiftModifier
        if (event.modifiers & (Qt.AltModifier | Qt.ControlModifier | Qt.MetaModifier)) {
            return false
        }
        const moves = { [Qt.Key_Left]: [1, 0], [Qt.Key_Right]: [-1, 0], [Qt.Key_Up]: [0, 1], [Qt.Key_Down]: [0, -1] }[event.key]
        // The arrows with Shift, and those that have no other use, go over a picture that is near.
        if (moves !== undefined && scene.zoom > 1 && (isShift || moves[0] === 0)) {
            scene.move(scene.moved.x + moves[0] * Theme.stageKeyStep, scene.moved.y + moves[1] * Theme.stageKeyStep)
            return true
        }
        switch (event.key) {
        case Qt.Key_Left:
            step(-1)
            return true
        case Qt.Key_Right:
            step(1)
            return true
        case Qt.Key_Home:
            pictures.select(0)
            return true
        case Qt.Key_End:
            pictures.select(pictures.count - 1)
            return true
        case Qt.Key_Plus:
        case Qt.Key_Equal:
            scene.bringNearer(Theme.stageZoomStep)
            return true
        case Qt.Key_Minus:
            scene.bringNearer(1 / Theme.stageZoomStep)
            return true
        case Qt.Key_0:
            scene.fit()
            return true
        }
        if (event.isAutoRepeat) {
            return false
        }
        switch (event.key) {
        case Qt.Key_Escape:
            backWanted(true)
            return true
        case Qt.Key_Delete:
            trashWanted()
            return true
        case Qt.Key_Space:
            play()
            return true
        case Qt.Key_Menu:
        case Qt.Key_F10: {
            if (event.key === Qt.Key_F10 && !isShift) {
                return false
            }
            const place = scene.mapToItem(null, scene.width / 2, scene.height / 2)
            menuWanted(place.x, place.y, true)
            return true
        }
        }
        return false
    }

    ground: Theme.stageGround
    edge: Theme.stageLine
    onVisibleChanged: {
        playing = false
        if (visible) {
            resting.stop()
            settled = entry
        }
    }

    AwakeRequest {
        active: root.playing
        reason: qsTr("Slideshow")
    }
    Timer {
        id: rest

        interval: Theme.slideshowStep
        repeat: true
        // One that is still being read has not been seen yet.
        running: root.playing && root.visible && (scene.ready || scene.failed)
        onTriggered: root.step(1)
    }

    component Tool: IconButton {
        overDark: true
        focusPolicy: Qt.StrongFocus
    }

    Item {
        id: bar

        width: parent.width
        height: Theme.toolBarHeight

        Tool {
            id: back

            x: Theme.toolBarPadding
            y: Math.round((parent.height - height) / 2)
            symbol: "left"
            text: qsTr("Back to the pictures")
            onClicked: root.backWanted(visualFocus)
        }
        Label {
            id: name

            readonly property real room: tools.x - Theme.toolBarGap - x - (position.visible ? position.width + Theme.stageNameGap : 0)

            x: back.x + back.width + Theme.toolBarGap
            width: Math.min(implicitWidth, room)
            height: parent.height
            text: Albums.nameOf(root.entry)
            weight: 600
            color: Theme.stageInk
            elide: Text.ElideRight
            Accessible.role: Accessible.Heading
        }
        Label {
            id: position

            visible: !root.narrow
            x: name.x + name.width + Theme.stageNameGap
            height: parent.height
            text: qsTr("%1 of %2").arg(root.row + 1).arg(root.pictures.count)
            size: Theme.f1
            color: Theme.stageInk3
            tabularDigits: true
        }
        Row {
            id: tools

            x: parent.width - Theme.toolBarPadding - width
            y: Math.round((parent.height - height) / 2)
            spacing: Theme.toolBarGap

            Tool {
                symbol: "zoomOut"
                text: qsTr("Farther")
                enabled: scene.zoom > 1
                onClicked: scene.bringNearer(1 / Theme.stageZoomStep)
            }
            T.AbstractButton {
                id: whole

                visible: !root.narrow
                width: Theme.stageZoomWidth
                height: Theme.iconButtonSize
                focusPolicy: Qt.StrongFocus
                hoverEnabled: true
                text: qsTr("Fit in the window")
                Accessible.name: text
                Accessible.description: amount.text
                onClicked: scene.fit()
                Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
                Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

                background: Rectangle {
                    radius: Theme.iconButtonRadius
                    color: whole.hovered ? Theme.stageFill2 : "transparent"

                    FocusRing {
                        byKeyboard: whole.visualFocus
                        focused: whole.activeFocus
                        controlRadius: Theme.iconButtonRadius
                        line: Theme.stageAccent
                    }
                }
                contentItem: Label {
                    id: amount

                    text: qsTr("%1%").arg(Math.round(scene.zoom * 100))
                    size: Theme.f1
                    color: Theme.stageInk
                    horizontalAlignment: Text.AlignHCenter
                    tabularDigits: true
                    Accessible.ignored: true
                }
            }
            Tool {
                symbol: "zoomIn"
                text: qsTr("Nearer")
                enabled: scene.zoom < Theme.stageMostZoom
                onClicked: scene.bringNearer(Theme.stageZoomStep)
            }
            Tool {
                visible: !root.narrow
                symbol: "rotate"
                text: qsTr("Rotate")
                onClicked: scene.rotate()
            }
            Tool {
                id: star

                symbol: "star"
                filled: root.favorite
                tint: root.favorite ? Theme.starColor : "transparent"
                text: qsTr("Favorite")
                Accessible.checkable: true
                Accessible.checked: root.favorite
                onClicked: root.starWanted()
            }
            Tool {
                visible: !root.narrow
                symbol: root.playing ? "pause" : "play"
                checked: root.playing
                enabled: root.pictures.count > 1
                text: qsTr("Slideshow")
                onClicked: root.play()
            }
            Tool {
                visible: !root.narrow
                symbol: "wall"
                enabled: !scene.failed
                text: qsTr("Use as wallpaper")
                onClicked: root.wallpaperWanted()
            }
            Tool {
                symbol: "trash"
                enabled: root.isOwn
                text: qsTr("Move to the trash")
                onClicked: root.trashWanted()
            }
        }
    }
    // In the grid, only the one where the person stops is read, so that it opens at once.
    onEntryChanged: visible ? settled = entry : resting.restart()
    Timer {
        id: resting

        interval: 200
        onTriggered: root.settled = root.entry
    }
    PictureStage {
        id: scene

        y: bar.height
        width: parent.width
        height: strip.y - y
        entry: root.settled
        onMenuWanted: (x, y) => root.menuWanted(x, y, false)
        onSwiped: by => root.step(by)
    }

    component Arrow: T.AbstractButton {
        id: arrow

        property string symbol: ""

        y: scene.y + Math.round((scene.height - height) / 2)
        width: Theme.stageArrowSize
        height: Theme.stageArrowSize
        visible: root.pictures.count > 1
        focusPolicy: Qt.StrongFocus
        hoverEnabled: true
        scale: down ? Theme.iconButtonPressedScale : 1
        Accessible.name: text
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }

        background: Rectangle {
            radius: Theme.iconButtonRadius
            color: Theme.stageArrowGround

            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                visible: arrow.hovered
                color: Theme.stageFill2
            }
            FocusRing {
                byKeyboard: arrow.visualFocus
                focused: arrow.activeFocus
                controlRadius: Theme.iconButtonRadius
                line: Theme.stageAccent
            }
        }
        contentItem: Item {
            Icon {
                anchors.centerIn: parent
                name: arrow.symbol
                iconColor: "#ffffff"
            }
        }
    }

    Arrow {
        x: Theme.stageArrowMargin
        symbol: "left"
        text: qsTr("Picture before")
        onClicked: root.step(-1)
    }
    Arrow {
        x: parent.width - width - Theme.stageArrowMargin
        symbol: "right"
        text: qsTr("Next picture")
        onClicked: root.step(1)
    }
    PictureStrip {
        id: strip

        y: parent.height - height
        width: parent.width
        height: implicitHeight
        pictures: root.pictures
        onChosen: row => root.pictures.select(row)
    }
}
