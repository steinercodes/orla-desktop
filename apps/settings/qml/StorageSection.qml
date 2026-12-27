import QtQuick
import Orla.Files
import Orla.Services
import Orla.Settings

Section {
    id: root

    function space(place) {
        return qsTr("%1 free of %2").arg(Storage.text(place.free)).arg(Storage.text(place.size))
    }
    function open(disc) {
        if (disc.state === "locked") {
            Guide.ask({ title: qsTr("Open %1").arg(disc.name), text: qsTr("This disc is protected. Orla does not keep its password."),
                label: qsTr("Password of the disc"), secret: true, confirmation: qsTr("Open"), length: 512, run: text => {
                    Discs.open(disc.id)
                    Discs.unlock(text)
                } })
        } else {
            Discs.open(disc.id)
        }
    }

    name: "store"
    title: qsTr("Storage")
    note: qsTr("What takes the space")
    symbol: "disk"
    head: StorageHead {}
    groups: [
        {
            title: "",
            rows: [
                row(qsTr("Trash"), TrashCan.count === 0 ? qsTr("Empty") : FileTexts.items(TrashCan.count), ...(TrashCan.count === 0 ? [] : [
                    { kind: "button", value: qsTr("Empty it"), run: () => Guide.ask(Errands.emptying()) }])),
                fact(qsTr("Items"), qsTr("Files and folders that are not hidden"), Storage.count.toLocaleString(Qt.locale(), "f", 0)),
                row(qsTr("Where everything is kept"), Storage.folder)
            ]
        },
        {
            title: qsTr("Discs"),
            rows: [
                ...Storage.places.map(place => Object.assign(row(place.system ? qsTr("This computer") : place.name !== "" ? place.name : place.folder,
                    space(place)), { symbol: "disk" })),
                ...Discs.all.map(disc => Object.assign(row(disc.name, DiscNames.note(disc), ...(disc.step !== "" ? [{ kind: "busy" }] : [
                    ...(disc.state !== "unknown" ? [{ kind: "button", value: qsTr("Open"), run: () => root.open(disc) }] : []),
                    { kind: "button", value: qsTr("Eject"), run: () => Discs.eject(disc.id) }
                ])), { symbol: "disk" }))
            ],
            isLong: true
        }
    ].filter(group => group.rows.length > 0)
}
