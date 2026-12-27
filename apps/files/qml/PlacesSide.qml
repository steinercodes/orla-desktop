pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App
import Orla.Files
import Orla.Services

// The side of design/Arquivos.dc.html: the places, the discs that the person puts in, and how much is used. With little
// room, only the symbols.
FocusScope {
    id: root

    required property url folder
    required property bool folded
    // To answer another program: only where files can be, and nothing is let go here.
    property bool choosing: false

    readonly property int padding: folded ? Theme.narrowSidePadding : Theme.sidePadding
    // The design counts from the edge of the window, and the frame has a part of it.
    readonly property int leftPadding: padding - Theme.frameSide
    readonly property int itemWidth: width - leftPadding - padding
    readonly property var system: Storage.places.find(one => one.system)

    signal chosen(url: url)
    signal placeMenuWanted(place: var, x: real, y: real, byKeyboard: bool)
    signal discChosen(disc: var)

    // The disc where this folder is, or undefined.
    function discOf(url) {
        return Discs.all.find(disc => disc.folder !== "" && Places.isInside(url, disc.folder))
    }

    implicitWidth: (folded ? Theme.narrowSideWidth : Theme.filesSideWidth) - Theme.frameSide
    Component.onCompleted: Storage.look()

    component Caption: Item {
        property alias text: words.text

        width: parent?.width ?? 0
        height: Theme.sideCaptionTop + words.height + Theme.sideCaptionBottom + Theme.sideSpacing
        visible: !root.folded

        Label {
            id: words

            x: Theme.sideCaptionPadding
            y: Theme.sideCaptionTop
            width: parent.width - 2 * x
            size: Theme.f0
            weight: 600
            color: Theme.frameInk3
            elide: Text.ElideRight
        }
    }

    Flickable {
        id: list

        function reveal(item) {
            const top = item.mapToItem(contentItem, 0, 0).y
            contentY = Math.max(0, Math.min(Math.max(0, contentHeight - height), Math.min(top, Math.max(contentY, top + item.height - height))))
        }

        y: Theme.contentLine + Theme.sideTopPadding
        width: root.width
        height: (used.visible ? used.y : root.height) - y
        contentHeight: names.height + Theme.sideListBottom
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        clip: true
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Places")

        Column {
            id: names

            x: root.leftPadding
            width: root.itemWidth

            Caption { text: qsTr("Places") }
            Column {
                width: parent.width
                spacing: Theme.sideSpacing

                Repeater {
                    model: root.choosing ? Places.all.filter(one => one.id !== "trash") : Places.all

                    SideItem {
                        id: item

                        required property place modelData

                        width: parent?.width ?? 0
                        text: modelData.name
                        symbol: modelData.symbol
                        iconOnly: root.folded
                        checked: Places.same(root.folder, modelData.url)
                        count: modelData.id === "trash" && TrashCan.count > 0 ? TrashCan.count.toString() : ""
                        focusPolicy: Qt.StrongFocus
                        onClicked: root.chosen(modelData.url)
                        onActiveFocusChanged: {
                            if (activeFocus) {
                                list.reveal(item)
                            }
                        }
                        Keys.onMenuPressed: openMenu(Theme.sideItemPadding, height, true)

                        function openMenu(x, y, byKeyboard) {
                            if (root.choosing) {
                                return
                            }
                            const place = mapToItem(null, x, y)
                            root.placeMenuWanted(modelData, place.x, place.y, byKeyboard)
                        }

                        TapHandler {
                            acceptedButtons: Qt.RightButton
                            onTapped: point => item.openMenu(point.position.x, point.position.y, false)
                        }
                        // The start takes nothing, as in the prototype.
                        FolderDrop {
                            folder: root.choosing || item.modelData.id === "home" ? "" : item.modelData.url
                            radius: Theme.sideItemRadius
                        }
                    }
                }
            }
            Caption {
                visible: !root.folded && Discs.all.length > 0
                text: qsTr("Devices")
            }
            Column {
                width: parent.width
                spacing: Theme.sideSpacing

                Repeater {
                    model: Discs.all

                    SideItem {
                        id: device

                        required property disc modelData

                        width: parent?.width ?? 0
                        text: modelData.name
                        symbol: "disk"
                        iconOnly: root.folded
                        checked: root.discOf(root.folder)?.id === modelData.id
                        focusPolicy: Qt.StrongFocus
                        enabled: modelData.state !== "unknown" && modelData.step === ""
                        opacity: enabled ? 1 : Theme.disabledOpacity
                        rightPadding: root.folded ? 0 : Theme.sideItemHeight
                        Accessible.description: DiscNames.note(modelData)
                        onClicked: root.discChosen(modelData)
                        onActiveFocusChanged: {
                            if (activeFocus) {
                                list.reveal(device)
                            }
                        }

                        IconButton {
                            visible: !root.folded && device.modelData.step === ""
                            x: parent.width - width
                            implicitWidth: Theme.sideItemHeight
                            implicitHeight: Theme.sideItemHeight
                            symbol: "upload"
                            symbolSize: Theme.smallIconSize
                            text: qsTr("Eject %1").arg(device.modelData.name)
                            onClicked: Discs.eject(device.modelData.id)
                        }
                        Spinner {
                            visible: device.modelData.step !== ""
                            x: root.folded ? Math.round((parent.width - width) / 2) : parent.width - width - Theme.sideItemPadding
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        FolderDrop {
                            folder: root.choosing || device.modelData.folder === "" ? "" : Places.urlOf(device.modelData.folder)
                            radius: Theme.sideItemRadius
                        }
                    }
                }
            }
        }
        ScrollBar {
            parent: list
            x: list.width - width
            height: list.height
            orientation: Qt.Vertical
            size: list.visibleArea.heightRatio
            position: list.visibleArea.yPosition
            near: over.hovered
            onPositionChanged: {
                if (pressed) {
                    list.contentY = position * list.contentHeight
                }
            }
        }
        HoverHandler { id: over }
    }
    Item {
        id: used

        readonly property real part: root.system ? 1 - root.system.free / Math.max(1, root.system.size) : 0

        visible: !root.folded && root.system !== undefined
        x: root.leftPadding + Theme.usedPadding
        y: parent.height - height
        width: root.itemWidth - 2 * Theme.usedPadding
        height: bar.y + bar.height + Theme.usedBottom - Theme.frameSide
        Accessible.role: Accessible.StaticText
        Accessible.name: root.system ? qsTr("%1 used of %2").arg(amount.text).arg(FileTexts.size(root.system.size)) : ""

        Label {
            id: words

            y: Theme.usedPadding
            width: parent.width - amount.width
            text: qsTr("Used space")
            size: Theme.f0
            color: Theme.ink2
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        Label {
            id: amount

            x: parent.width - width
            y: words.y
            text: root.system ? FileTexts.size(root.system.size - root.system.free) : ""
            size: Theme.f0
            color: Theme.ink2
            tabularDigits: true
            Accessible.ignored: true
        }
        Rectangle {
            id: bar

            y: words.y + words.height + Theme.usedGap
            width: parent.width
            height: Theme.usedBarHeight
            radius: Theme.usedBarRadius
            color: Theme.fill2

            Rectangle {
                width: Math.max(height, Math.round(parent.width * used.part))
                height: parent.height
                radius: parent.radius
                color: Theme.accent
            }
        }
    }
    Keys.onUpPressed: event => step(-1, event)
    Keys.onDownPressed: event => step(1, event)

    // The arrows go from one place to the other, as in the settings.
    function step(by, event) {
        const all = [...Places.all.map(one => one.url), ...Discs.all.filter(disc => disc.folder !== "").map(disc => Places.urlOf(disc.folder))]
        const here = all.findIndex(url => Places.same(url, folder))
        event.accepted = here >= 0 && all[here + by] !== undefined
        if (event.accepted) {
            chosen(all[here + by])
        }
    }
}
