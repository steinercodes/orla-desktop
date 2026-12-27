pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Orla
import Orla.Services

// The side of design/Ajustes.dc.html: whose computer it is, the search, and the sections. With little room, only icons.
FocusScope {
    id: root

    required property Sections sections
    required property string current
    required property bool folded
    property alias search: field.text

    signal chosen(section: string)
    signal searchAccepted()

    readonly property int padding: folded ? Theme.narrowSidePadding : Theme.sidePadding
    // The design counts from the edge of the window, and the frame has a part of it.
    readonly property int leftPadding: padding - Theme.frameSide
    readonly property int itemWidth: width - leftPadding - padding

    function focusSearch() {
        field.forceActiveFocus(Qt.ShortcutFocusReason)
        field.selectAll()
    }

    implicitWidth: (folded ? Theme.narrowSideWidth : Theme.sideWidth) - Theme.frameSide
    onFoldedChanged: {
        if (folded) {
            field.clear()
        }
    }

    T.AbstractButton {
        id: account

        x: root.leftPadding
        y: Theme.contentLine + Theme.sideTopPadding
        width: root.itemWidth
        height: Theme.accountHeight
        hoverEnabled: true
        focusPolicy: Qt.StrongFocus
        text: OwnAccount.name
        Accessible.role: Accessible.Button
        Accessible.name: qsTr("Accounts: %1, on the computer %2").arg(OwnAccount.name).arg(ComputerName.name)
        Accessible.onPressAction: click()
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click() }
        Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click() }
        onClicked: root.chosen("user")

        background: Rectangle {
            radius: Theme.sideItemRadius
            color: account.hovered ? Theme.fill : Qt.alpha(Theme.fill, 0)

            Behavior on color {
                enabled: Theme.motionEnabled
                ColorTransition {}
            }
            FocusRing {
                byKeyboard: account.visualFocus
                focused: account.activeFocus
                controlRadius: Theme.sideItemRadius
            }
        }
        contentItem: Item {
            AccountFace {
                id: face

                x: root.folded ? Math.round((parent.width - width) / 2) : Theme.sideItemPadding
                anchors.verticalCenter: parent.verticalCenter
                name: OwnAccount.name
                symbol: OwnAccount.symbol
                picture: OwnAccount.picture
                accent: OwnAccount.accent
                letterSize: Theme.faceLetterSize
            }
            Column {
                anchors.verticalCenter: parent.verticalCenter
                x: face.x + face.width + Theme.accountGap
                width: parent.width - x - Theme.sideItemPadding
                visible: !root.folded

                Label {
                    width: parent.width
                    text: OwnAccount.name
                    weight: 650
                    leading: 1.3
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
                Label {
                    width: parent.width
                    text: ComputerName.name
                    size: Theme.f0
                    color: Theme.frameInk3
                    elide: Text.ElideRight
                    Accessible.ignored: true
                }
            }
        }
    }
    SearchField {
        id: field

        x: root.leftPadding
        y: account.y + account.height + Theme.sideSpacing + Theme.sideSearchTop
        width: root.itemWidth
        visible: !root.folded
        overFrame: true
        placeholder: qsTr("Search the settings")
        onAccepted: root.searchAccepted()
    }
    Flickable {
        id: list

        function reveal(item) {
            const top = item.mapToItem(contentItem, 0, 0).y
            contentY = Math.max(0, Math.min(Math.max(0, contentHeight - height),
                Math.min(top - Theme.sideItemHeight, Math.max(contentY, top + item.height + Theme.sideItemHeight - height))))
        }

        // All the width, or the ring of the focus would be cut.
        y: root.folded ? account.y + account.height + Theme.sideSpacing
            : field.y + field.height + Theme.sideSearchBottom + Theme.sideSpacing
        width: root.width
        height: root.height - y
        contentHeight: names.height + Theme.sideListBottom
        boundsBehavior: Flickable.StopAtBounds
        acceptedButtons: Qt.NoButton
        clip: true
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Sections")

        Column {
            id: names

            x: root.leftPadding
            width: root.itemWidth

            Repeater {
                model: root.sections.groups

                Column {
                    id: group

                    required property var modelData

                    width: parent?.width ?? 0

                    Item {
                        width: parent.width
                        height: Theme.sideCaptionTop + caption.height + Theme.sideCaptionBottom
                        visible: caption.text !== "" && !root.folded

                        Label {
                            id: caption

                            x: Theme.sideCaptionPadding
                            y: Theme.sideCaptionTop
                            width: parent.width - 2 * x
                            text: group.modelData.title
                            size: Theme.f0
                            weight: 600
                            color: Theme.frameInk3
                            elide: Text.ElideRight
                        }
                    }
                    Repeater {
                        model: group.modelData.sections

                        SideItem {
                            id: item

                            required property Section modelData

                            width: parent?.width ?? 0
                            text: modelData.title
                            symbol: modelData.symbol
                            iconOnly: root.folded
                            checked: root.current === modelData.name
                            onClicked: root.chosen(modelData.name)
                            onActiveFocusChanged: {
                                if (activeFocus) {
                                    list.reveal(item)
                                }
                            }
                            onCheckedChanged: {
                                if (checked) {
                                    Qt.callLater(list.reveal, item)
                                }
                            }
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
    // The arrows also go from one section to the other.
    Keys.onUpPressed: event => root.step(-1, event)
    Keys.onDownPressed: event => root.step(1, event)

    function step(step, event) {
        const all = sections.all
        const index = all.findIndex(section => section.name === current)
        event.accepted = index >= 0 && all[index + step] !== undefined && search === ""
        if (event.accepted) {
            chosen(all[index + step].name)
        }
    }
}
