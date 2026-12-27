import QtQml
import Orla.Files

// The properties of some files: F.props of design/orla-core.js.
QtObject {
    id: root

    property var entries: []
    // How many things there are in the only folder that they are, or -1.
    property int items: -1

    readonly property string title: entries.length > 1 ? qsTr("Selection") : entries[0]?.name ?? ""
    readonly property var facts: entries.length > 0 ? FileFacts.properties(entries, size, items) : []
    readonly property FolderSize size: FolderSize {}

    function begin(files) {
        entries = files
        size.files = files.map(one => one.url)
        size.measure()
    }
    function end() {
        size.files = []
    }
}
