pragma Singleton
import QtQml
import Orla.Files
import Orla.Settings

// What is told about some files, beside of them and in their properties: d.rows and F.props of the prototype.
QtObject {
    function pair(name, value) {
        return { name: name, value: value }
    }
    function sizeOf(size) {
        return size === null ? "" : FileTexts.size(size.bytes) + (size.measuring ? "…" : "")
    }
    // Where something is, or where it was before it went to the trash.
    function placeOf(entry) {
        const path = entry.path
        if (Places.same(entry.url, Places.home)) {
            return "~"
        }
        return path === "" ? "" : Places.shortPath(path.slice(0, Math.max(1, path.lastIndexOf("/"))))
    }
    function dateOf(moment) {
        return FileTexts.date(moment, Desktop.hours24)
    }

    // "size" is the FolderSize that measures them, or null, and "items" how many things there are in a folder, or -1.
    function beside(entries, size, items) {
        if (entries.length > 1) {
            return [pair(qsTr("Selected items"), entries.length.toString()), pair(qsTr("Size"), sizeOf(size))]
        }
        const entry = entries[0]
        return [
            pair(qsTr("Type"), entry.broken ? qsTr("Broken link") : entry.typeName),
            pair(qsTr("Size"), sizeOf(size)),
            pair(qsTr("Content"), entry.folder && items >= 0 ? FileTexts.items(items) : ""),
            pair(qsTr("Modified"), entry.modified.getTime() > 0 ? dateOf(entry.modified) : ""),
            pair(Places.isInTrash(entry.url) ? qsTr("Where it was") : qsTr("Place"), placeOf(entry))
        ].filter(one => one.value !== "")
    }
    function properties(entries, size, items) {
        if (entries.length > 1) {
            return [pair(qsTr("Items"), entries.length.toString()), pair(qsTr("Size"), sizeOf(size))]
        }
        const entry = entries[0]
        const created = entry.path === "" || Places.isInTrash(entry.url) ? null : FileTexts.created(entry.path)
        return [
            pair(qsTr("Type"), entry.broken ? qsTr("Broken link") : entry.typeName),
            pair(Places.isInTrash(entry.url) ? qsTr("Where it was") : qsTr("Place"), placeOf(entry)),
            pair(qsTr("Size"), sizeOf(size)),
            pair(qsTr("Content"), entry.folder && items >= 0 ? FileTexts.items(items) : ""),
            pair(qsTr("Created"), created !== null && created.getTime() > 0 ? dateOf(created) : ""),
            pair(qsTr("Modified"), entry.modified.getTime() > 0 ? dateOf(entry.modified) : ""),
            pair(qsTr("Access"), Places.isInTrash(entry.url) ? "" : entry.writable ? qsTr("Read and write") : qsTr("Only read"))
        ].filter(one => one.value !== "")
    }
}
