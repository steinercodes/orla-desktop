pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services
import Orla.Shell

// The welcome: a sea that fills the monitor, and the steps that make Orla the one of this person. What they choose is
// already in use at once, so there is nothing to confirm, and they may leave at any moment.
FocusScope {
    id: root

    // There is a wireless card, and no cable takes its place.
    property bool offersNetwork: false
    // There is something to hear them with.
    property bool offersSounds: Sound.output.id !== ""
    property string current: "hello"
    // The first word of the name, or nothing while it is not known.
    readonly property string who: OwnAccount.name.trim().split(" ")[0]
    // The one in use stays when a cable comes, or when the sound goes.
    readonly property bool hasNetwork: offersNetwork || current === "network"
    readonly property bool hasSounds: offersSounds || current === "sounds"
    readonly property list<string> everyStep: ["face", "colors", "style", "wallpaper", "comfort", "sounds", "network", "moves"]
    readonly property var steps: everyStep.filter(step => step === "network" ? hasNetwork : step !== "sounds" || hasSounds)
    readonly property int place: steps.indexOf(current)
    readonly property bool inPanel: place >= 0
    // Where the next page comes from: 1 for the right.
    property int side: 1
    // The desktop is already there, behind what is left of the sea.
    property bool leaving: false
    // The person was already using the desktop, and asked for it.
    property bool returning: false
    // While the sea covers everything there is nothing else to see.
    property bool shown: false
    property bool triedMenu: false
    property bool triedOverview: false
    readonly property alias tide: sea

    // The person came to the end, or wants no more. The desktop may be prepared.
    signal finished()
    signal closed()

    function go(step) {
        side = step < 0 ? -1 : 1
        const next = place + step
        current = !inPanel ? (step > 0 ? steps[0] : current) : next < 0 ? "hello" : steps[next] ?? "ready"
        Qt.callLater(focusCurrent)
    }
    function focusCurrent() {
        if (inPanel) {
            forward.forceActiveFocus(Qt.OtherFocusReason)
            root.Accessible.announce(panelTitle)
        } else {
            (current === "hello" ? hello : ready).takeFocus()
        }
    }
    function leave() {
        if (!leaving) {
            leaving = true
            shown = false
            sea.leave()
        }
    }
    // One of the keys of the whole session. True when nothing else may do it: what it opens would be over the welcome.
    function take(shortcut) {
        if (leaving) {
            return false
        }
        if (shortcut === "launch") {
            triedMenu = true
        } else if (shortcut === "overview") {
            triedOverview = true
        }
        return ["launch", "overview", "terminal", "files", "settings", "cal", "deskNew"].includes(shortcut)
    }

    readonly property WelcomePage page: (pages.itemAt(everyStep.indexOf(current)) as Step)?.content ?? null
    readonly property string panelTitle: page?.title ?? ""

    component Step: Loader {
        readonly property WelcomePage content: item as WelcomePage
    }

    Component.onCompleted: {
        if (returning) {
            sea.arrive()
        } else {
            shown = true
            sea.rise()
        }
        hello.takeFocus()
    }
    Keys.onEscapePressed: {
        if (inPanel) {
            go(-1)
        }
    }

    WelcomeTide {
        id: sea

        scene: Qt.size(root.width, root.height)
        still: !Theme.motionEnabled || !root.visible
        // It goes up while the person goes on, and the day ends where it began.
        sun: root.inPanel ? Qt.point(Theme.welcomeSunPlace, .56 - .34 * root.place / Math.max(1, root.steps.length - 1)) : Qt.point(.5, .665)
        onArrived: root.shown = !root.leaving
        onCovered: root.finished()
        onGone: root.closed()
    }
    WelcomeSea {
        anchors.fill: parent
        tide: sea
    }
    WelcomeHero {
        id: hello

        anchors.fill: parent
        here: root.current === "hello" && root.shown
        greeting: root.who !== "" ? qsTr("Hello, %1").arg(root.who) : qsTr("Hello")
        title: qsTr("Welcome to Orla")
        note: qsTr("In a minute, this place is going to feel like yours.\nEverything can be changed later.")
        action: qsTr("Begin")
        other: qsTr("Not now")
        onActed: root.go(1)
        onOtherwise: root.leave()
    }
    WelcomeHero {
        id: ready

        anchors.fill: parent
        here: root.current === "ready" && root.shown
        greeting: qsTr("All ready")
        title: root.who !== "" ? qsTr("Good sailing, %1").arg(root.who) : qsTr("Good sailing")
        note: qsTr("What you chose is in Settings.\nThis introduction is there too, in About.")
        action: qsTr("Enter Orla")
        onActed: root.leave()
    }

    Item {
        id: panel

        readonly property bool open: root.inPanel && root.shown
        readonly property real room: root.height - Theme.welcomeTopRoom - Theme.welcomeMargin
        readonly property real pageRoom: room - 2 * Theme.welcomePadding - foot.height - Theme.welcomeFootGap
        readonly property real wanted: root.page?.implicitHeight ?? 0
        property real pageHeight: 0

        // The one of a page that goes away stays until the panel is gone.
        onWantedChanged: {
            if (wanted > 0) {
                pageHeight = wanted
            }
        }
        x: Math.round((parent.width - width) / 2)
        y: Math.max(Theme.welcomeTopRoom, Math.round((parent.height - height) / 2))
        width: Math.min(Theme.welcomeWidth, parent.width - 2 * Theme.welcomeMargin)
        height: 2 * Theme.welcomePadding + Math.min(pageHeight, pageRoom) + Theme.welcomeFootGap + foot.height
        opacity: open ? 1 : 0
        visible: opacity > 0
        enabled: open
        transform: Translate {
            y: panel.open ? 0 : Theme.welcomePanelRise

            Behavior on y {
                enabled: Theme.motionEnabled
                NumberAnimation {
                    duration: Theme.welcomeRiseDuration
                    easing.type: Easing.BezierSpline
                    easing.bezierCurve: Theme.easingCurve
                }
            }
        }

        Behavior on opacity {
            enabled: Theme.motionEnabled
            NumberAnimation { duration: panel.open ? Theme.wideDuration : Theme.quickDuration }
        }
        Behavior on height {
            enabled: Theme.motionEnabled && panel.opacity > 0
            NumberAnimation {
                duration: Theme.wideDuration
                easing.type: Easing.BezierSpline
                easing.bezierCurve: Theme.easingCurve
            }
        }

        // The compositor cannot blur what is in this same window. The sea is drawn a second time instead, already soft.
        RoundedClip {
            anchors.fill: parent
            visible: Theme.effectiveGlass > 0
            radius: Theme.launcherRadius

            WelcomeSea {
                anchors.fill: parent
                tide: sea
                corner: Qt.point(panel.x, panel.y)
                blur: Theme.blurRadius
            }
        }
        Glass {
            anchors.fill: parent
            radius: Theme.launcherRadius
            density: Theme.launcherDensity
            shadow: Theme.shadow3
        }

        Item {
            id: book

            x: Theme.welcomePadding
            y: Theme.welcomePadding
            width: parent.width - 2 * x
            height: parent.height - 2 * Theme.welcomePadding - Theme.welcomeFootGap - foot.height

            Repeater {
                id: pages

                // All of them, so that no page is made again when one more is offered.
                model: root.everyStep

                Step {
                    id: page

                    required property string modelData
                    readonly property int place: root.steps.indexOf(modelData)
                    readonly property bool here: root.current === modelData
                    // The next one is prepared while the person is busy with this one.
                    readonly property bool near: place >= 0 && Math.abs(place - root.place) <= 1
                    property bool wasNear: false

                    onNearChanged: wasNear = wasNear || near
                    Component.onCompleted: wasNear = near
                    active: wasNear
                    asynchronous: !here
                    width: book.width
                    height: book.height
                    opacity: 0
                    visible: opacity > 0
                    enabled: here
                    source: Qt.resolvedUrl({
                        face: "WelcomeFace.qml", colors: "WelcomeColors.qml", style: "WelcomeStyles.qml", wallpaper: "WelcomeWallpapers.qml",
                        comfort: "WelcomeComfort.qml", sounds: "WelcomeSounds.qml", network: "WelcomeNetwork.qml", moves: "WelcomeMoves.qml"
                    }[modelData])
                    onHereChanged: turn()
                    onLoaded: {
                        content.here = Qt.binding(() => page.here && root.shown)
                        content.room = Qt.binding(() => panel.pageRoom)
                        const moves = item as WelcomeMoves
                        if (moves) {
                            moves.triedMenu = Qt.binding(() => root.triedMenu)
                            moves.triedOverview = Qt.binding(() => root.triedOverview)
                        }
                        if (here) {
                            turn()
                        }
                    }

                    function turn() {
                        coming.stop()
                        going.stop()
                        if (!Theme.motionEnabled) {
                            opacity = here ? 1 : 0
                            x = 0
                        } else if (here) {
                            coming.restart()
                        } else {
                            going.restart()
                        }
                    }

                    SequentialAnimation {
                        id: coming

                        PropertyAction { target: page; property: "x"; value: root.side * Theme.welcomePageShift }
                        PauseAnimation { duration: Theme.quickDuration / 2 }
                        ParallelAnimation {
                            NumberAnimation { target: page; property: "opacity"; to: 1; duration: Theme.mediumDuration }
                            NumberAnimation {
                                target: page
                                property: "x"
                                to: 0
                                duration: Theme.wideDuration
                                easing.type: Easing.BezierSpline
                                easing.bezierCurve: Theme.easingCurve
                            }
                        }
                    }
                    ParallelAnimation {
                        id: going

                        NumberAnimation { target: page; property: "opacity"; to: 0; duration: Theme.quickDuration }
                        NumberAnimation {
                            target: page
                            property: "x"
                            to: -root.side * Theme.welcomePageShift
                            duration: Theme.quickDuration
                            easing.type: Easing.InQuad
                        }
                    }
                }
            }
        }
        Item {
            id: foot

            x: Theme.welcomePadding
            y: parent.height - height - Theme.welcomePadding
            width: parent.width - 2 * x
            height: Theme.controlHeight

            Button {
                text: qsTr("Back")
                symbol: "left"
                symbolSize: Theme.smallIconSize
                onClicked: root.go(-1)
            }
            Row {
                anchors.centerIn: parent
                spacing: Theme.welcomeDotGap
                Accessible.role: Accessible.StaticText
                Accessible.name: qsTr("Step %1 of %2").arg(root.place + 1).arg(root.steps.length)

                Repeater {
                    model: root.steps.length

                    // The mark of the application in use, in the dock.
                    Rectangle {
                        required property int index
                        readonly property bool here: index === root.place

                        width: here ? Theme.activeTideWidth : Theme.tideWidth
                        height: Theme.tideWidth
                        radius: height / 2
                        color: index <= root.place ? Theme.accent : Theme.line2

                        Behavior on width {
                            enabled: Theme.motionEnabled
                            NumberAnimation {
                                duration: Theme.tideDuration
                                easing.type: Easing.BezierSpline
                                easing.bezierCurve: Theme.easingCurve
                            }
                        }
                        Behavior on color {
                            enabled: Theme.motionEnabled
                            ColorTransition { duration: Theme.tideDuration }
                        }
                    }
                }
            }
            Button {
                id: forward

                anchors.right: parent.right
                primary: true
                text: root.place === root.steps.length - 1 ? qsTr("Finish") : qsTr("Continue")
                Accessible.description: root.panelTitle
                onClicked: root.go(1)
            }
        }
    }
    WelcomeRise {
        x: root.width - width - Theme.welcomeMargin
        y: Theme.welcomeMargin
        width: skip.width
        height: skip.height
        shown: panel.open

        WelcomeButton {
            id: skip

            enabled: panel.open
            text: qsTr("Skip")
            onClicked: root.leave()
        }
    }
}
