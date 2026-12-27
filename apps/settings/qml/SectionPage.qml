pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.App

// The page of a section, from its description.
Page {
    id: root

    required property Section section
    required property AppMenu menu

    // Brings this row to the middle and marks it for a moment.
    function mark(title, byKeyboard) {
        for (let i = 0; i < groups.count; ++i) {
            const group = groups.itemAt(i) as Group
            const found = group?.find(title)
            if (found) {
                center(found)
                found.mark(byKeyboard)
                return
            }
        }
    }

    // After a click with the keyboard on something that is not here any more.
    function focusFirst() {
        const first = section.inside ? back : heading.nextItemInFocusChain(true)
        first?.forceActiveFocus(Qt.TabFocusReason)
    }

    component Group: Column {
        id: group

        required property int index
        required property Section section
        required property AppMenu menu
        readonly property var spec: section.shownGroups[index]

        function find(title) {
            for (let i = 0; i < lines.count; ++i) {
                const line = lines.itemAt(i) as SettingRow
                if (line?.title === title) {
                    return line
                }
            }
            return null
        }

        spacing: Theme.pageSpacing

        GroupTitle {
            width: parent.width
            visible: text !== ""
            text: group.spec?.title ?? ""
        }
        SettingsGroup {
            width: parent.width
            visible: lines.count > 0
            label: group.spec?.title ?? ""

            Repeater {
                id: lines

                model: Count { wanted: group.spec?.rows.length ?? 0 }

                SettingRow {
                    required property int index

                    row: group.spec?.rows[index]
                    menu: group.menu
                }
            }
        }
    }

    Item {
        visible: root.section.inside
        width: parent.width
        height: back.height + Theme.backButtonTop

        Button {
            id: back

            x: Theme.backButtonLeft
            y: Theme.backButtonTop
            leftPadding: Theme.backButtonPadding
            symbol: "left"
            symbolSize: Theme.smallIconSize
            text: root.section.title
            onClicked: Guide.go(root.section.name)
        }
    }
    PageTitle {
        id: heading

        width: parent.width
        title: root.section.inside ? root.section.thingTitle : root.section.title
        note: root.section.inside ? "" : root.section.note
    }
    Loader {
        width: parent.width
        visible: active
        active: root.section.head !== null && !root.section.inside
        sourceComponent: root.section.head
    }
    Repeater {
        id: groups

        model: Count { wanted: root.section.shownGroups.length }

        Group {
            width: parent?.width ?? 0
            section: root.section
            menu: root.menu
        }
    }
}
