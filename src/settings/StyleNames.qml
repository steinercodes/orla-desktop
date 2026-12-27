pragma Singleton
import QtQml

// O.STYLES of design/orla-janelas.js: the name of each style of the design, and what it is like.
QtObject {
    readonly property var texts: ({
        ilhas: [qsTr("Islands"), qsTr("Bar in three islands and a floating dock")],
        horizonte: [qsTr("Horizon"), qsTr("Everything in a strip at the bottom")],
        leme: [qsTr("Helm"), qsTr("Dock on the side and a thin bar at the top")],
        farol: [qsTr("Lighthouse"), qsTr("A clean screen, with the dock only when needed")],
        cais: [qsTr("Pier"), qsTr("Windows with their names in the bar")],
        estibordo: [qsTr("Starboard"), qsTr("Floating dock on the right and a single bar")]
    })
    // The one in use, or empty.
    readonly property string inUse: Desktop.style !== "" ? texts[Desktop.style][0] : Desktop.ownStyle
    readonly property string current: inUse !== "" ? inUse : qsTr("Custom style")
}
