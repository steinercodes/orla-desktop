import QtQml

// A part of the settings. Its rows are data, so that the search reads the same that the page shows: each group is
// { title, rows }, and each row { title, note, symbol, icon, ownIcon, reason, controls }. The bindings on "groups" keep them
// up to date. SettingControl.qml draws the controls.
QtObject {
    id: root

    required property string name
    required property string title
    required property string note
    required property string symbol
    property var groups: []
    // What the page shows before the groups.
    property Component head: null

    // The person came from another one.
    signal opened()

    // Something of the section that has a page of its own, such as a network. When there is no such thing, or not any more,
    // it has no title, and the page is the one of the section.
    property string thing: ""
    property string thingTitle: ""
    property var thingGroups: []
    readonly property bool inside: thing !== "" && thingTitle !== ""
    readonly property var shownGroups: inside ? thingGroups : groups

    // A preference that cannot change now has the reason in place of its note.
    function row(title, note, ...controls) {
        return { title: title, note: note, controls: controls }
    }
    function toggle(title, note, value, set) {
        return row(title, note, { kind: "switch", value: value, set: set })
    }
    function range(title, note, value, from, to, unit, set, step = 1) {
        return row(title, note, { kind: "range", value: value, from: from, to: to, step: step, unit: unit, set: set })
    }
    // "options" are pairs of a value and its name. A few of them are always seen, and more go to a list.
    function choice(title, note, options, value, set) {
        return row(title, note, { kind: "choice", options: options, value: value, set: set })
    }
    // "otherwise" is the name of a value that is not one of the options.
    function list(title, note, options, value, set, otherwise = "") {
        return row(title, note, { kind: "list", options: options, value: value, set: set, otherwise: otherwise })
    }
    function fact(title, note, value) {
        return row(title, note, { kind: "fact", value: value })
    }
    function button(title, note, name, run) {
        return row(title, note, { kind: "button", value: name, run: run })
    }
    // To another section.
    function link(title, note, symbol, section) {
        return Object.assign(button(title, note, qsTr("Open"), () => Guide.go(section)), { symbol: symbol })
    }
    function nameOf(options, value) {
        return (options.find(option => option[0] === value) ?? options[0])?.[1] ?? ""
    }
}
