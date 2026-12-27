pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Files

// Where one picture is seen: whole, or nearer, moved and turned. As in design/Galeria.dc.html, but it never goes out of
// sight, and a picture on its side also fits.
Item {
    id: root

    required property fileEntry entry

    property real zoom: 1 // 1 is the whole picture.
    property int turn: 0
    property point moved: Qt.point(0, 0)
    // As wide and high as it is seen, before it is brought nearer.
    readonly property bool isSideways: turn % 180 !== 0
    readonly property size whole: Qt.size(picture.implicitWidth, picture.implicitHeight)
    readonly property real fitting: whole.width > 0 && whole.height > 0
        ? Math.min(width / (isSideways ? whole.height : whole.width), height / (isSideways ? whole.width : whole.height)) : 1
    readonly property bool failed: picture.status === Image.Error
    readonly property bool ready: picture.status === Image.Ready
    readonly property string source: {
        const url = entry.url.toString()
        return url.startsWith("file:") ? "image://picture/" + entry.modified.getTime() + "/" + encodeURIComponent(entry.path) : url
    }

    // How much is asked of the reader: the pixels of the place, times this.
    property int detail: 1
    property size asked: Qt.size(0, 0)
    // It goes there at once, and not in a movement.
    property bool jumps: false

    // The place is one of the window.
    signal menuWanted(x: real, y: real)
    // By a finger, to the one before or after.
    signal swiped(by: int)

    // Around a point, counted from the middle.
    function bringNearer(factor, x = 0, y = 0) {
        const next = Math.max(1, Math.min(Theme.stageMostZoom, zoom * factor))
        const part = next / zoom
        zoom = next
        move(x - (x - moved.x) * part, y - (y - moved.y) * part)
        reading.restart()
    }
    function fit() {
        zoom = 1
        moved = Qt.point(0, 0)
    }
    function rotate() {
        turn += 90
        move(moved.x, moved.y)
    }
    // Only as far as its border.
    function move(x, y) {
        const wide = (isSideways ? whole.height : whole.width) * fitting * zoom
        const high = (isSideways ? whole.width : whole.height) * fitting * zoom
        const mostX = Math.max(0, (wide - width) / 2)
        const mostY = Math.max(0, (high - height) / 2)
        moved = Qt.point(Math.max(-mostX, Math.min(mostX, x)), Math.max(-mostY, Math.min(mostY, y)))
    }
    function ask() {
        if (width <= 0 || height <= 0) {
            return
        }
        const long = Math.max(width, height) * Screen.devicePixelRatio
        const short = Math.min(width, height) * Screen.devicePixelRatio
        // A picture that is higher than wide is as high as the place, unless it lies on its side.
        const place = isSideways ? Qt.size(Math.ceil(short), Math.ceil(long)) : Qt.size(Math.ceil(width * Screen.devicePixelRatio), Math.ceil(height * Screen.devicePixelRatio))
        const wanted = Qt.size(place.width * detail, place.height * detail)
        // What is there already has as many pixels, or all that the file has.
        const isEnough = wanted.width <= asked.width && wanted.height <= asked.height
        const isAll = ready && asked.width > 0 && whole.width < asked.width - 1 && whole.height < asked.height - 1
        if (!isEnough && !isAll) {
            asked = wanted
        }
    }

    clip: true
    Accessible.role: Accessible.Graphic
    Accessible.name: Albums.nameOf(entry)
    Component.onCompleted: ask()
    onSourceChanged: {
        jumps = true
        turn = 0
        fit()
        detail = 1
        asked = Qt.size(0, 0)
        ask()
        picture.source = source
        Qt.callLater(() => { root.jumps = false })
    }
    onIsSidewaysChanged: ask()
    onWidthChanged: reading.restart()
    onHeightChanged: reading.restart()

    component Movement: NumberAnimation {
        duration: Theme.stageDuration
        easing.type: Easing.BezierSpline
        easing.bezierCurve: Theme.easingCurve
    }

    // Not while the person is still at it.
    Timer {
        id: reading

        interval: 200
        onTriggered: {
            root.detail = Math.max(root.detail, Math.ceil(root.zoom))
            root.ask()
            root.move(root.moved.x, root.moved.y)
        }
    }
    Item {
        id: frame

        readonly property bool glides: Theme.motionEnabled && !root.jumps && !hand.isMoving

        x: Math.round((root.width - width) / 2) + root.moved.x
        y: Math.round((root.height - height) / 2) + root.moved.y
        width: root.whole.width * root.fitting
        height: root.whole.height * root.fitting
        scale: root.zoom
        rotation: root.turn
        visible: !root.failed

        Behavior on x {
            enabled: frame.glides
            Movement {}
        }
        Behavior on y {
            enabled: frame.glides
            Movement {}
        }
        Behavior on width {
            enabled: frame.glides && !reading.running
            Movement {}
        }
        Behavior on height {
            enabled: frame.glides && !reading.running
            Movement {}
        }
        Behavior on scale {
            enabled: frame.glides
            Movement {}
        }
        Behavior on rotation {
            enabled: frame.glides
            Movement {}
        }

        Image {
            id: picture

            anchors.fill: parent
            asynchronous: true
            cache: false
            // The one before stays until the next one is read, and so does a rougher one of the same picture.
            retainWhileLoading: true
            sourceSize: root.asked
            fillMode: Image.Stretch
            opacity: slow.isLate ? 0 : 1
        }
        // One that moves is in the place of the picture that does not.
        Loader {
            anchors.fill: parent
            active: root.visible && root.ready && Theme.motionEnabled && Pictures.moves(root.entry.url)

            sourceComponent: AnimatedImage {
                source: root.entry.url
                cache: false
                fillMode: Image.Stretch
                Accessible.ignored: true
            }
        }
    }
    Timer {
        id: slow

        property bool isLate: false

        interval: 400
        running: picture.status === Image.Loading && root.detail === 1
        onRunningChanged: isLate = false
        onTriggered: isLate = true
    }
    Loader {
        anchors.centerIn: parent
        active: slow.isLate
        sourceComponent: Spinner { text: qsTr("Opening the picture") }
    }
    TextColumn {
        visible: root.failed
        x: Math.round((parent.width - width) / 2)
        y: Math.round((parent.height - height) / 2)
        width: Math.min(parent.width - 2 * (Theme.stageArrowMargin * 2 + Theme.stageArrowSize), Theme.emptyWidth)
        height: implicitHeight
        spacing: Theme.emptyGap

        Label {
            width: parent.width
            text: qsTr("This picture cannot be opened")
            size: Theme.f3
            weight: 600
            color: Theme.stageInk
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        Label {
            width: parent.width
            text: qsTr("It is damaged, too large, or of a type that this computer cannot read.")
            color: Theme.stageInk3
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
    }

    MouseArea {
        id: hand

        property point from: Qt.point(0, 0)
        property point origin: Qt.point(0, 0)
        property bool isMoving: false
        property bool isTouch: false

        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: root.zoom > 1 ? isMoving ? Qt.ClosedHandCursor : Qt.OpenHandCursor : Qt.ArrowCursor
        onWheel: wheel => {
            if (wheel.angleDelta.y !== 0) {
                root.bringNearer(Math.pow(Theme.stageWheelStep, wheel.angleDelta.y / 120), wheel.x - width / 2, wheel.y - height / 2)
            }
        }
        onPressed: mouse => {
            isTouch = mouse.source !== Qt.MouseEventNotSynthesized
            if (mouse.button === Qt.RightButton) {
                const place = mapToItem(null, mouse.x, mouse.y)
                root.menuWanted(place.x, place.y)
                return
            }
            from = Qt.point(mouse.x, mouse.y)
            origin = root.moved
        }
        onPositionChanged: mouse => {
            if (root.zoom > 1 && mouse.buttons & Qt.LeftButton && !pinch.active) {
                isMoving = true
                root.move(origin.x + mouse.x - from.x, origin.y + mouse.y - from.y)
            }
        }
        onReleased: mouse => {
            const by = mouse.x - from.x
            if (isTouch && root.zoom === 1 && mouse.button === Qt.LeftButton && Math.abs(by) > Theme.stageSwipe && Math.abs(by) > 2 * Math.abs(mouse.y - from.y)) {
                root.swiped(by < 0 ? 1 : -1)
            }
            isMoving = false
        }
        onCanceled: isMoving = false
        onDoubleClicked: mouse => {
            if (mouse.button !== Qt.LeftButton) {
                return
            }
            if (root.zoom > 1) {
                root.fit()
            } else {
                root.bringNearer(Theme.stageDoubleClickZoom, mouse.x - width / 2, mouse.y - height / 2)
            }
        }
        onPressAndHold: mouse => {
            if (isTouch && !isMoving) {
                const place = mapToItem(null, mouse.x, mouse.y)
                root.menuWanted(place.x, place.y)
            }
        }
    }
    PinchHandler {
        id: pinch

        target: null
        onScaleChanged: delta => root.bringNearer(delta, centroid.position.x - root.width / 2, centroid.position.y - root.height / 2)
    }
}
