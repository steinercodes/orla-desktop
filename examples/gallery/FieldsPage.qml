import QtQuick
import Orla

Page {
    id: root

    title: qsTr("Fields")
    note: qsTr("Escape empties the search field")

    SettingsGroup {
        width: parent.width
        label: root.title

        SettingsRow {
            title: qsTr("Text")

            TextField { width: 246; label: qsTr("Text"); placeholder: qsTr("Write something") }
        }
        SettingsRow {
            title: qsTr("Text with an error")
            note: qsTr("The message leaves when there is no digit")

            TextField {
                width: 246
                label: qsTr("Text with an error")
                text: qsTr("Room 12")
                error: /\d/.test(text) ? qsTr("Use only letters.") : ""
            }
        }
        SettingsRow {
            title: qsTr("Search")

            SearchField { width: 246; label: qsTr("Search"); placeholder: qsTr("Search for a setting") }
        }
        SettingsRow {
            title: qsTr("Text, off")

            TextField { width: 246; label: qsTr("Text, off"); text: qsTr("Cannot be changed"); enabled: false }
        }
    }
}
