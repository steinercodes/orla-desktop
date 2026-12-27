import Orla.Files
import Orla.Services

Section {
    id: root

    function save() {
        const documents = Places.folder("documents")
        PreferenceCopy.save(documents.toString() !== "" ? documents : Places.home, qsTr("Preferences of Orla") + ".json")
    }
    function bringBack(file) {
        if (PreferenceCopy.look(file)) {
            Guide.ask({ title: qsTr("Bring these preferences back?"),
                text: qsTr("They take the place of the ones of now, also of your styles and shortcuts. Your files stay as they are."),
                confirmation: qsTr("Bring back"), run: () => PreferenceCopy.bring() })
        }
    }

    name: "backup"
    title: qsTr("Copy and versions")
    note: qsTr("Store, bring back and update")
    symbol: "history"
    groups: [
        {
            title: qsTr("Preferences"),
            rows: [
                button(qsTr("Store a copy"), qsTr("Creates a file in Documents with all of the settings"), qsTr("Store"), () => save()),
                button(qsTr("Bring back"), qsTr("Choose a file of preferences"), qsTr("Choose"),
                    () => Guide.pick({ title: qsTr("Choose a file of preferences"), folder: Places.folder("documents"),
                        filters: [{ name: qsTr("Preferences of Orla"), patterns: ["*.json"] }] }, file => bringBack(file)))
            ]
        },
        {
            title: qsTr("Version"),
            rows: [
                fact(qsTr("Updates"), qsTr("They come together with the ones of the system"), qsTr("Version %1").arg(System.version))
            ]
        },
        {
            title: qsTr("Start again"),
            rows: [
                button(qsTr("Restore only the preferences"), qsTr("Your files and events stay"), qsTr("Restore"),
                    () => Guide.ask({ title: qsTr("Restore the preferences?"),
                        text: qsTr("Appearance, styles and shortcuts go back to the original. Files and events stay."),
                        confirmation: qsTr("Restore"), run: () => PreferenceCopy.restore() }))
            ]
        }
    ]
}
