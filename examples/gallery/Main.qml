pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Settings

Window {
    id: window

    property int page: 0
    readonly property var pages: [
        { name: qsTr("Appearance"), symbol: "palette", content: appearance },
        { name: qsTr("Buttons"), symbol: "mouse", content: buttons },
        { name: qsTr("Fields"), symbol: "edit", content: fields },
        { name: qsTr("Choices"), symbol: "sliders", content: choices },
        { name: qsTr("Icons"), symbol: "grid", content: icons },
        { name: qsTr("Text"), symbol: "doc", content: text }
    ]

    // The window of Configurações in referencias/11.
    width: 1000
    height: 680
    minimumWidth: 560
    minimumHeight: 400
    visible: true
    title: qsTr("Orla gallery")
    color: Theme.frame

    AppearanceFollower {}

    Component { id: appearance; AppearancePage {} }
    Component { id: buttons; ButtonsPage {} }
    Component { id: fields; FieldsPage {} }
    Component { id: choices; ChoicesPage {} }
    Component { id: icons; IconsPage {} }
    Component { id: text; TextPage {} }

    Column {
        id: side

        x: 10
        y: 10
        width: 226
        spacing: 2
        Accessible.role: Accessible.List
        Accessible.name: qsTr("Sections")

        Repeater {
            model: window.pages

            SideItem {
                required property int index
                required property var modelData
                width: side.width
                text: modelData.name
                symbol: modelData.symbol
                checked: index === window.page
                onClicked: window.page = index
            }
        }
    }
    ContentSheet {
        anchors { fill: parent; leftMargin: 246; rightMargin: Theme.sheetMargin; topMargin: Theme.sheetMargin; bottomMargin: Theme.sheetMargin }

        Loader {
            anchors.fill: parent
            sourceComponent: window.pages[window.page]?.content ?? appearance
        }
    }
}
