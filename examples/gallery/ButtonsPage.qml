pragma ComponentBehavior: Bound
import QtQuick
import Orla

Page {
    id: root

    title: qsTr("Buttons")
    note: qsTr("Try the pointer, Tab, Space and Enter. The last ones of each row are off")

    component Pair: Row {
        id: pair
        property string name
        property string symbol
        property bool primary
        property bool danger

        spacing: 10

        Repeater {
            model: [true, false]

            Button {
                required property bool modelData
                text: pair.name
                symbol: pair.symbol
                primary: pair.primary
                danger: pair.danger
                enabled: modelData
            }
        }
    }

    SettingsGroup {
        width: parent.width
        label: root.title

        SettingsRow { title: qsTr("Common"); Pair { name: qsTr("Cancel") } }
        SettingsRow { title: qsTr("With a symbol"); Pair { name: qsTr("New folder"); symbol: "newFolder" } }
        SettingsRow { title: qsTr("Primary"); Pair { name: qsTr("Save"); primary: true } }
        SettingsRow { title: qsTr("Danger"); Pair { name: qsTr("Delete"); danger: true } }
        SettingsRow { title: qsTr("Primary and danger"); Pair { name: qsTr("Delete"); primary: true; danger: true } }
    }
    Heading { text: qsTr("Only a symbol") }
    SettingsGroup {
        width: parent.width
        label: qsTr("Only a symbol")

        SettingsRow {
            title: qsTr("Common, on and off")

            Row {
                spacing: 4

                IconButton { text: qsTr("Search"); symbol: "search" }
                IconButton { id: view; text: qsTr("Show as a list"); symbol: "list"; checkable: true; checked: true }
                IconButton { text: qsTr("Remove"); symbol: "trash"; enabled: false }
            }
        }
    }
}
