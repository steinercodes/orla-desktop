pragma ComponentBehavior: Bound
import QtQuick
import Orla
import Orla.Services

// The page of the programs that go on without a window. The design has no place for them in the bar.
QuickPage {
    id: root

    // For the moment in which a program ends, until its row goes away too.
    property backgroundProgram nobody

    signal used(id: string, from: Item)
    signal menuRequested(id: string, from: Item)

    title: qsTr("In the background")
    foot: qsTr("Applications settings")

    QuickSection {
        title: qsTr("Without a window")
        visible: BackgroundPrograms.all.length > 0

        Repeater {
            model: root.visible ? BackgroundPrograms.all.length : 0

            QuickRow {
                id: row

                required property int index
                readonly property backgroundProgram entry: BackgroundPrograms.all[index] ?? root.nobody

                width: parent?.width ?? 0
                text: entry.name
                note: entry.urgent ? [qsTr("Needs you"), entry.note].filter(Boolean).join(". ") : entry.note
                action: entry.hasMenu && !entry.onlyMenu ? qsTr("Menu") : ""
                picture: ProgramIcon { entry: row.entry }
                onClicked: root.used(entry.id, control)
                onActed: root.menuRequested(entry.id, actionButton)
            }
        }
    }
    Label {
        visible: BackgroundPrograms.all.length === 0
        x: Theme.quickNotePadding
        width: parent.width - 2 * x
        text: qsTr("No program is in the background now.")
        color: Theme.ink2
        wrapMode: Text.Wrap
    }
}
