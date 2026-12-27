import QtQml
import Orla.Files

// With which application some files are opened, for those that have none, for programs, and for who wants another one.
QtObject {
    id: root

    property var entries: []
    property var applications: []
    property string chosen: ""
    // How many of them say that they open this type.
    property int suited: 0
    property bool always: false

    readonly property string title: entries.length > 1 ? qsTr("Open %n item(s) with", "", entries.length) : qsTr("Open “%1” with").arg(entries[0]?.name ?? "")
    readonly property string text: applications.length === 0 ? qsTr("No application of this computer takes files.") : ""
    readonly property string confirmation: applications.length > 0 ? qsTr("Open") : ""
    readonly property bool ready: chosen !== ""

    function begin(files) {
        entries = files
        const first = FileOpener.applicationsFor(files[0])
        applications = [...first, ...FileOpener.otherApplications(files[0])]
        suited = first.length
        chosen = first[0]?.id ?? ""
        always = false
    }
    function open(from) {
        FileOpener.openWith(entries, chosen, always, from)
    }
}
