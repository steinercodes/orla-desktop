pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Files
import Orla.Services
import Orla.Shell

// The menu of applications: .lbox in design/Main.dc.html. The search ignores accents and capital letters.
FocusScope {
    id: root

    required property list<appEntry> favorites
    required property list<appEntry> applications
    // What the pointer or the keyboard changes in an application goes there little by little, and not at once.
    property bool lively: true
    // The files that have the text in their names, and whether there may still be more.
    property list<fileEntry> files: []
    property bool looking: false
    // While it is closed, it is as when it opens. The text itself stays until then: a screen reader follows the cursor of
    // a field and the focus, also into a window that is gone.
    property bool away: false
    readonly property string search: away ? "" : field.text
    readonly property bool searching: search.trim() !== ""
    readonly property bool isEmpty: searching && applications.length === 0 && files.length === 0
    // The list changes its height, and the box goes with it up to this.
    property int maximumHeight: Theme.launcherHeight
    // What Enter does. The focus stays in the field, so somebody who does not see the results has to be told.
    readonly property string outcome: {
        const found = !searching ? "" : applications.length > 0 ? applications[0].name : files.length > 0 ? files[0].name : ""
        return found !== "" ? qsTr("Enter opens %1").arg(found) : isEmpty && !looking ? qsTr("Nothing found") : ""
    }

    signal opened(entry: appEntry)
    signal fileOpened(entry: fileEntry)
    signal fileMenuRequested(entry: fileEntry, point: point)
    signal menuRequested(entry: appEntry, point: point)
    // Of a section, or of the first one.
    signal settingsRequested(section: string)
    signal lockRequested()
    signal restartRequested()
    signal turnOffRequested()
    signal leaveRequested()

    // Just before it opens.
    function reset() {
        field.clear()
        list.contentY = 0
        field.forceActiveFocus()
    }
    function buttons() {
        const all = []
        for (const section of [first, second]) {
            for (let i = 0; section.visible && i < section.count; ++i) {
                all.push(section.itemAt(i))
            }
        }
        for (let i = 0; third.visible && i < found.count; ++i) {
            all.push(found.itemAt(i))
        }
        return all
    }
    // To the next one in this direction, by where they are.
    function move(horizontal, step) {
        const all = buttons()
        const index = all.findIndex(button => button.activeFocus)
        let next = null
        if (index < 0) {
            next = step > 0 ? all[0] : null
        } else if (horizontal) {
            next = all[index + step] ?? null
        } else {
            const place = button => button.mapToItem(sections, button.width / 2, 0)
            const here = place(all[index])
            const rows = all.map(button => ({ button: button, at: place(button) }))
                .filter(one => step > 0 ? one.at.y > here.y + 1 : one.at.y < here.y - 1)
            const nearest = Math[step > 0 ? "min" : "max"](...rows.map(one => one.at.y))
            next = rows.filter(one => Math.abs(one.at.y - nearest) < 1)
                .reduce((best, one) => !best || Math.abs(one.at.x - here.x) < Math.abs(best.at.x - here.x) ? one : best, null)?.button ?? null
        }
        if (next) {
            next.forceActiveFocus(Qt.TabFocusReason)
            const top = next.mapToItem(sections, 0, 0).y
            list.contentY = Math.max(0, Math.min(list.contentHeight - list.height,
                top < list.contentY ? top : Math.max(list.contentY, top + next.height - list.height)))
        } else if (step < 0) {
            field.forceActiveFocus(Qt.TabFocusReason)
        }
    }

    component Caption: Item {
        property alias text: words.text
        property int padding: Theme.launcherCaptionPadding

        width: parent.width
        height: padding + words.implicitHeight + Theme.launcherCaptionGap

        Label {
            id: words

            x: Theme.launcherCaptionPadding
            y: parent.padding
            size: Theme.f0
            weight: 600
            color: Theme.frameInk3
            Accessible.role: Accessible.Heading
        }
    }
    component Section: Column {
        id: section

        property alias title: caption.text
        property list<appEntry> entries: []
        readonly property int count: repeater.count
        readonly property int columns: Math.max(1, Math.floor((width + Theme.launcherCellGap) / (Theme.launcherCellWidth + Theme.launcherCellGap)))
        readonly property real cell: (width - Theme.launcherCellGap * (columns - 1)) / columns
        property bool marksFirst: false

        function itemAt(index) {
            return repeater.itemAt(index)
        }

        width: sections.width
        visible: entries.length > 0

        // The search leaves what it had already found where it is.
        EntryModel {
            id: kept

            entries: section.entries
        }
        Caption { id: caption }
        Grid {
            columns: section.columns
            columnSpacing: Theme.launcherCellGap
            rowSpacing: Theme.launcherCellGap

            Repeater {
                id: repeater

                model: kept.rows

                LauncherItem {
                    id: item

                    required property int index

                    first: section.marksFirst && index === 0
                    lively: root.lively
                    width: section.cell
                    onClicked: root.opened(entry)
                    Keys.onMenuPressed: root.menuRequested(entry, item.mapToItem(root, item.width / 2, item.height / 2))

                    TapHandler {
                        acceptedButtons: Qt.RightButton
                        onTapped: eventPoint => root.menuRequested(item.entry, item.mapToItem(root, eventPoint.position))
                    }
                }
            }
        }
    }

    implicitWidth: Theme.launcherWidth
    implicitHeight: Math.min(maximumHeight, 2 * Theme.launcherPadding + field.implicitHeight + 2 * Theme.launcherSpacing
        + body.implicitHeight + footer.height)
    Accessible.role: Accessible.Dialog
    Accessible.name: qsTr("Applications menu")
    Keys.onPressed: event => {
        const inField = field.activeFocus
        if (event.key === Qt.Key_Down) {
            move(false, 1)
        } else if (event.key === Qt.Key_Up && !inField) {
            move(false, -1)
        } else if ((event.key === Qt.Key_Left || event.key === Qt.Key_Right) && !inField) {
            move(true, event.key === Qt.Key_Right ? 1 : -1)
        } else {
            return
        }
        event.accepted = true
    }

    onOutcomeChanged: telling.restart()

    // Not with each letter.
    Timer {
        id: telling

        interval: 400
        onTriggered: {
            if (root.outcome !== "") {
                field.Accessible.announce(root.outcome, Accessible.Polite)
            }
        }
    }
    Glass {
        anchors.fill: parent
        radius: Theme.launcherRadius
        density: Theme.launcherDensity
    }
    // Clicks on the box must not reach what closes it.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
    }
    SearchField {
        id: field

        x: Theme.launcherPadding
        y: Theme.launcherPadding
        width: parent.width - 2 * Theme.launcherPadding
        large: true
        emptiesOnEscape: false
        overFrame: true
        focus: true
        placeholder: qsTr("Search applications and files")
        onEdited: list.contentY = 0
        onAccepted: {
            if (root.searching && root.applications.length > 0) {
                root.opened(root.applications[0])
            } else if (root.searching && root.files.length > 0) {
                root.fileOpened(root.files[0])
            }
        }
    }
    Item {
        id: body

        implicitHeight: nothing.visible ? nothing.height : sections.implicitHeight
        x: Theme.launcherPadding
        y: field.y + field.height + Theme.launcherSpacing
        width: field.width
        height: root.height - y - Theme.launcherSpacing - footer.height - Theme.launcherPadding

        Flickable {
            id: list

            anchors.fill: parent
            // The names and the focus rings reach the sides of the box.
            anchors.leftMargin: -leftMargin
            anchors.rightMargin: -rightMargin
            leftMargin: Theme.launcherCaptionPadding
            rightMargin: Theme.launcherCaptionPadding
            contentWidth: sections.width
            contentHeight: sections.implicitHeight
            flickableDirection: Flickable.VerticalFlick
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Column {
                id: sections

                width: body.width

                Section {
                    id: first

                    title: qsTr("Favorites")
                    entries: root.searching ? [] : root.favorites
                }
                Section {
                    id: second

                    title: root.searching ? qsTr("Applications") : qsTr("All applications")
                    entries: root.applications
                    marksFirst: root.searching
                }
                Column {
                    id: third

                    width: parent.width
                    visible: root.searching && root.files.length > 0

                    Caption {
                        text: qsTr("Files")
                        padding: Theme.launcherFilesCaptionPadding
                    }
                    Repeater {
                        id: found

                        model: third.visible ? root.files : []

                        LauncherFile {
                            id: file

                            required property int index
                            required property fileEntry modelData

                            width: third.width
                            entry: modelData
                            first: index === 0 && root.applications.length === 0
                            onClicked: root.fileOpened(entry)
                            Keys.onMenuPressed: root.fileMenuRequested(entry, file.mapToItem(root, file.width / 2, file.height / 2))

                            TapHandler {
                                acceptedButtons: Qt.RightButton
                                onTapped: eventPoint => root.fileMenuRequested(file.entry, file.mapToItem(root, eventPoint.position))
                            }
                        }
                    }
                }
            }
        }
        // How much of the list there is, and where it is.
        Rectangle {
            visible: list.visibleArea.heightRatio < 1
            x: parent.width + 6
            y: list.visibleArea.yPosition * list.height
            width: 4
            height: Math.max(24, list.visibleArea.heightRatio * list.height)
            radius: 2
            color: Theme.line2
        }
        Column {
            id: nothing

            visible: root.isEmpty && !root.looking
            width: parent.width
            topPadding: Theme.emptyPadding
            bottomPadding: Theme.emptyPadding
            spacing: Theme.emptySpacing

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Nothing found")
                size: Theme.f3
                weight: 600
                Accessible.role: Accessible.AlertMessage
            }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Try another word or check the spelling.")
                color: Theme.frameInk3
            }
        }
    }
    Item {
        id: footer

        x: Theme.launcherPadding
        y: root.height - Theme.launcherPadding - height
        width: field.width
        height: 1 + Theme.launcherFooterPadding + Theme.controlHeight

        Rectangle {
            width: parent.width
            height: 1
            color: Theme.controlLine
        }
        T.AbstractButton {
            id: account

            y: 1 + Theme.launcherFooterPadding
            width: actions.x - Theme.launcherFooterSpacing
            height: Theme.controlHeight
            focusPolicy: Qt.StrongFocus
            text: OwnAccount.name
            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Accounts: %1").arg(text)
            Accessible.onPressAction: click()
            Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
            Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
            onClicked: root.settingsRequested("user")

            background: FocusRing {
                byKeyboard: account.visualFocus
                focused: account.activeFocus
                controlRadius: Theme.launcherAccountRadius
            }
            contentItem: Item {
                AccountFace {
                    id: face

                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.launcherFaceSize
                    name: OwnAccount.name
                    symbol: OwnAccount.symbol
                    picture: OwnAccount.picture
                    accent: OwnAccount.accent
                }
                Label {
                    x: face.width + Theme.launcherAccountGap
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - x
                    text: account.text
                    weight: 600
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
            }
        }
        Row {
            id: actions

            anchors.right: parent.right
            y: 1 + Theme.launcherFooterPadding
            spacing: Theme.launcherFooterSpacing

            Button {
                text: qsTr("Settings")
                symbol: "sliders"
                onClicked: root.settingsRequested("")
            }
            IconButton {
                visible: ScreenLock.available
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Lock")
                symbol: "lock"
                onClicked: root.lockRequested()
            }
            IconButton {
                visible: PowerActions.canRestart
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Restart")
                symbol: "restart"
                onClicked: root.restartRequested()
            }
            IconButton {
                visible: PowerActions.canTurnOff
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Turn off")
                symbol: "power"
                onClicked: root.turnOffRequested()
            }
            // Where the session cannot turn the computer off, this is the way out.
            IconButton {
                visible: !PowerActions.canTurnOff
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Leave")
                symbol: "logout"
                onClicked: root.leaveRequested()
            }
        }
    }
}
