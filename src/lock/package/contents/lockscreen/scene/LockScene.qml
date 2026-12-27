pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Effects
import Orla
import ".."

// The designed lock screen of one monitor: design/Bloqueio.dc.html. What the session does not tell is not shown, and nothing
// that it tells is needed to enter. The login screen is the same one, with accounts and sessions to choose.
FocusScope {
    id: root

    required property LockSession session
    required property string userName
    required property var preferences

    // How the person appears. Some of the pictures come with the wallpapers.
    property var portrait: ({
        symbol: preferences.FaceSymbol, accent: preferences.FaceAccent,
        picture: pictures.status === Loader.Ready ? preferences.FacePicture : ""
    })

    // LockContent of src/lock/reader, or null. Without a type, because that module may be missing.
    property var told: holder?.told ?? null
    property string contentSource: "SessionContent.qml"
    readonly property var holder: content.item
    property var accounts: [] // [{name, picture}], of the others.
    property var sessions: [] // [{id, name}]
    property string chosenSession: ""
    property string notice: "" // Of what is happening. Nothing can be chosen meanwhile.
    property date now: minute.now

    property string menu: "" // "session", "accessibility" or "power".
    // What the person is asked: "restart" or "turnOff", or "trouble" for why it did not happen.
    property string question: ""
    // This screen, and not the one of another monitor, asked for something.
    property bool waitsAnswer: false
    property bool waitsNotice: false
    readonly property int troubleNumber: told?.trouble.number ?? 0
    // As text, which only changes together with what it says.
    readonly property string possible: told?.actions.join() ?? ""
    readonly property string clock: ["stacked", "corner", "hands"].includes(preferences.Clock) ? preferences.Clock : "center"
    readonly property var powerNames: ({
        suspend: [qsTr("Suspend"), "moon"], restart: [qsTr("Restart"), "restart"], turnOff: [qsTr("Turn off"), "power"]
    })
    readonly property var powerActions: possible.split(",").filter(Boolean).map(name => (
        { text: powerNames[name][0], symbol: powerNames[name][1], run: () => root.leave(name) }))

    readonly property var sessionChoices: sessions.map(session => ({
        text: session.name, symbol: "windows", checked: () => session.id === root.chosenSession,
        run: () => { root.sessionChosen(session.id); root.settleFocus() }
    }))
    // The states are functions, so that a change does not make the rows again and lose the focus.
    readonly property var accessibilityActions: [
        { text: qsTr("Bigger text"), symbol: "zoomIn", checked: () => Theme.textScale > 105,
          run: () => Theme.textScale = Theme.textScale > 105 ? 100 : 120 },
        { text: qsTr("High contrast"), symbol: "auto", checked: () => Theme.highContrast,
          run: () => Theme.highContrast = !Theme.highContrast },
        { text: qsTr("Reduce motion"), symbol: "pause", checked: () => Theme.reducedMotion,
          run: () => Theme.reducedMotion = !Theme.reducedMotion }
    ]

    signal accountChosen(var account)
    signal sessionChosen(string id)

    focus: true

    Component.onCompleted: {
        Theme.dark = preferences.Dark
        Theme.accentId = preferences.Accent
        if (preferences.CustomAccent !== "") {
            Theme.customAccent = preferences.CustomAccent
        }
        Theme.fontId = preferences.Font
        LockText.hours24 = preferences.Hours24
        Theme.highContrast = preferences.HighContrast
        Theme.reducedMotion = preferences.ReducedMotion
        Theme.powerSaving = preferences.PowerSaving
        Theme.textScale = preferences.TextScale
    }
    Binding {
        target: LockEffects
        property: "accelerated"
        value: root.GraphicsInfo.api !== GraphicsInfo.Software && root.GraphicsInfo.api !== GraphicsInfo.Unknown
    }

    // Apart, because the lock has to work without them.
    Loader {
        id: content

        source: root.contentSource
    }
    Loader {
        id: pictures

        source: "WallpaperSource.qml"
    }

    // The time of a timer does not go on while the computer sleeps, so one until the next minute would come late.
    Timer {
        id: minute

        property date now: new Date()

        interval: 1000
        repeat: true
        running: true
        onTriggered: {
            const next = new Date()
            if (Math.floor(next.getTime() / 60000) !== Math.floor(now.getTime() / 60000)) {
                now = next
            }
        }
    }

    Backdrop {
        id: backdrop

        anchors.fill: parent
        wallpaper: pictures.status === Loader.Ready ? root.preferences.Wallpaper : ""
        blur: root.preferences.Blur
        focused: root.session.opened
    }
    // 24 px of blur and 1.4 of saturation, once for every glass of the scene.
    MultiEffect {
        id: softBackdrop

        anchors.fill: backdrop
        source: LockEffects.available ? backdrop : null
        visible: false
        autoPaddingEnabled: false
        blurEnabled: true
        blurMax: 64
        blur: .92
        saturation: .4
    }

    LockFace {
        id: face

        width: root.width
        height: root.height
        y: root.session.opened ? -70 : 0
        opacity: root.session.opened ? 0 : 1
        visible: opacity > 0
        enabled: root.question === ""
        now: root.now
        clock: root.clock
        told: root.told
        blurredBackdrop: softBackdrop
        onProceed: root.session.open()
        onNoticeChosen: id => {
            root.waitsNotice = true
            root.told.act("notice:" + id)
            root.session.open()
        }

        Behavior on y { StageMotion {} }
        Behavior on opacity { NumberAnimation { duration: Theme.motionEnabled ? 300 : 0 } }
    }
    AuthStage {
        id: auth

        width: root.width
        height: root.height
        y: root.session.opened ? 0 : 60
        opacity: root.session.opened ? 1 : 0
        visible: opacity > 0
        enabled: root.question === ""
        now: root.now
        userName: root.userName
        portrait: root.portrait
        notice: root.notice
        session: root.session
        blurredBackdrop: softBackdrop

        Behavior on y { StageMotion {} }
        Behavior on opacity { NumberAnimation { duration: Theme.motionEnabled ? 360 : 0 } }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 22
        y: 16
        spacing: 13

        Repeater {
            model: root.told?.indicators ?? []

            Item {
                id: indicator

                required property var modelData

                width: modelData.symbol ? Theme.iconSize : label.implicitWidth
                height: label.implicitHeight
                Accessible.role: Accessible.StaticText
                Accessible.name: modelData.name

                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: Boolean(indicator.modelData.symbol)
                    name: indicator.modelData.symbol ?? ""
                    iconColor: Theme.lockInk
                }
                LockLabel {
                    id: label

                    text: indicator.modelData.text ?? ""
                    weight: 600
                    tabularDigits: true
                    shadowOpacity: .5
                    shadowSize: 8
                }
            }
        }
    }
    // As many as there are, up to the buttons of the other corner.
    Flickable {
        id: crowd

        x: 24
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 22
        width: Math.min(contentWidth, root.width - 24 - corner.width - 44)
        height: Theme.lockControlHeight
        contentWidth: people.width
        contentHeight: height
        // Only when they do not fit: the glass has no edge to be cut otherwise.
        clip: contentWidth > width
        enabled: root.question === "" && root.notice === ""
        visible: root.notice === ""

        Row {
            id: people

            spacing: 8

            Repeater {
                model: root.accounts

                AccountChip {
                    required property var modelData

                    account: modelData
                    blurredBackdrop: softBackdrop
                    onActiveFocusChanged: {
                        if (activeFocus) {
                            crowd.contentX = Math.max(Math.min(crowd.contentX, x), x + width - crowd.width)
                        }
                    }
                    onClicked: {
                        root.menu = ""
                        root.accountChosen(modelData)
                    }
                }
            }
        }
    }
    Row {
        id: corner

        enabled: root.question === "" && root.notice === ""
        visible: root.notice === ""
        anchors.right: parent.right
        anchors.rightMargin: 18
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        spacing: 4

        RoundButton {
            id: sessionButton

            blurredBackdrop: softBackdrop
            // With only one there is nothing to choose.
            visible: root.sessions.length > 1
            symbol: "windows"
            text: qsTr("Session: %1").arg(root.sessions.find(one => one.id === root.chosenSession)?.name ?? "")
            active: root.menu === "session"
            onClicked: root.toggleMenu("session")
        }
        RoundButton {
            id: accessibility

            blurredBackdrop: softBackdrop
            symbol: "access"
            text: qsTr("Accessibility")
            active: root.menu === "accessibility"
            onClicked: root.toggleMenu("accessibility")
        }
        RoundButton {
            id: power

            blurredBackdrop: softBackdrop
            visible: root.powerActions.length > 0
            symbol: "power"
            text: qsTr("Energy")
            active: root.menu === "power"
            onClicked: root.toggleMenu("power")
        }
    }
    Loader {
        id: menuLoader

        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 74
        active: root.menu !== ""
        focus: active
        sourceComponent: LockMenu {
            focus: true
            entries: root.menu === "power" ? root.powerActions
                : root.menu === "session" ? root.sessionChoices : root.accessibilityActions
            blurredBackdrop: softBackdrop
            onDismissed: root.toggleMenu(root.menu)
        }
    }
    Loader {
        anchors.fill: parent
        active: root.question !== ""
        focus: active
        sourceComponent: LockQuestion {
            readonly property bool restarts: root.question === "restart"

            focus: true
            title: root.question === "trouble" ? root.told?.trouble.title ?? ""
                : restarts ? qsTr("Restart the computer?") : qsTr("Turn the computer off?")
            text: root.question === "trouble" ? root.told?.trouble.text ?? ""
                : root.told?.hasWindows ? qsTr("The open windows will be closed. Save what is open in them first.") : ""
            confirmation: root.question === "trouble" ? "" : restarts ? qsTr("Restart") : qsTr("Turn off")
            refusal: root.question === "trouble" ? qsTr("Close") : qsTr("Cancel")
            onConfirmed: {
                root.waitsAnswer = true
                root.told?.act(root.question)
                root.endQuestion()
            }
            onDismissed: root.endQuestion()
        }
    }

    // The first letter is kept: people type the password without looking at the clock.
    Keys.onPressed: event => {
        if (question !== "" || notice !== "") {
            return
        }
        if (session.opened) {
            if (event.key === Qt.Key_Escape) {
                session.close()
                event.accepted = true
            }
            return
        }
        const modifiers = [Qt.Key_Shift, Qt.Key_Control, Qt.Key_Alt, Qt.Key_AltGr, Qt.Key_Meta, Qt.Key_CapsLock, Qt.Key_Tab,
                           Qt.Key_Backtab]
        if (modifiers.includes(event.key)) {
            return
        }
        session.open()
        const isText = event.text.length === 1 && event.text > " " && event.text !== "\x7f"
        if (isText && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
            session.draft = event.text
        }
        event.accepted = true
    }

    Connections {
        target: root.session

        // Only for its sound.
        function onRejectedChanged() {
            if (root.session.rejected) {
                root.told?.act("refused")
            }
        }
        function onOpenedChanged() {
            // The person gave up, and with it the notice.
            if (!root.session.opened && root.waitsNotice) {
                root.waitsNotice = false
                root.told?.act("notice:")
            }
            root.settleFocus()
        }
    }

    onTroubleNumberChanged: {
        if (troubleNumber > 0 && waitsAnswer) {
            waitsAnswer = false
            menu = ""
            question = "trouble"
        }
    }

    // Only what cannot be undone asks first.
    function leave(action: string) {
        menu = ""
        if (action === "suspend") {
            waitsAnswer = true
            told?.act(action)
            settleFocus()
        } else {
            question = action
        }
    }

    function endQuestion() {
        question = ""
        settleFocus()
    }

    function settleFocus() {
        menu = ""
        if (session.opened) {
            auth.settleFocus()
        } else {
            // The scene itself, so that any key opens the question.
            face.forceActiveFocus()
        }
    }

    function toggleMenu(name: string) {
        const opener = { power: power, session: sessionButton, accessibility: accessibility }[name]
        menu = menu === name ? "" : name
        if (menu) {
            menuLoader.forceActiveFocus()
        } else {
            opener.forceActiveFocus()
        }
    }
}
