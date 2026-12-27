import QtQuick
import Orla as O

// The controls of cells.json in the places of reference/controls-*.png, all of them at rest.
Rectangle {
    id: root

    required property var cells
    property var controls: ({})

    width: 1440
    height: 1920
    color: O.Theme.sheet

    Component { id: buttonType; O.Button {} }
    Component { id: iconButtonType; O.IconButton { text: "x" } }
    Component { id: fieldType; O.TextField {} }
    Component { id: searchType; O.SearchField {} }
    Component { id: switchType; O.Switch { text: "x" } }
    Component { id: sliderType; O.Slider { label: "x"; to: 100 } }
    Component { id: segmentsType; O.SegmentedControl { label: "x" } }
    Component { id: sideItemType; O.SideItem {} }
    Component { id: selectType; O.SelectButton { label: "x" } }
    Component { id: keysType; O.KeyButton { text: "x" } }
    Component { id: swatchType; O.Swatch { text: "x" } }
    Component { id: tileType; O.Tile {} }
    Component {
        id: cardType

        O.ChoiceCard {
            id: card

            property color tone

            O.RoundedClip {
                width: parent.width
                height: Math.round(width * 10 / 16)
                radius: O.Theme.pictureRadius

                Rectangle {
                    anchors.fill: parent
                    color: card.tone
                }
            }
            Item { width: 1; height: O.Theme.centeredCardTextGap }
            O.Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: card.text
                weight: 600
            }
        }
    }
    Component { id: rowType; O.SettingsRow {} }
    Component { id: groupType; O.SettingsGroup {} }
    Component { id: sheetType; O.ContentSheet {} }
    Component { id: frameType; Rectangle { color: O.Theme.solidFrame } }

    function create(cell, box) {
        const place = Object.assign({ x: 12, y: 12 }, cell.width ? { width: cell.width } : {})
        switch (cell.type) {
        case "button":
            const kind = (cell.kind || "").split(" ")
            return buttonType.createObject(box, Object.assign(place, {
                text: cell.text, primary: kind.includes("p"), danger: kind.includes("d"), symbol: cell.icon || "" }))
        case "iconButton":
            return iconButtonType.createObject(box, Object.assign(place, { symbol: cell.icon, checked: !!cell.checked }))
        case "field":
            return fieldType.createObject(box, Object.assign(place, { text: cell.text || "", placeholder: cell.placeholder || "" }))
        case "error":
            return fieldType.createObject(box, Object.assign(place, { text: cell.text, error: cell.error }))
        case "search":
            return searchType.createObject(box, Object.assign(place, { placeholder: cell.placeholder }))
        case "switch":
            return switchType.createObject(box, Object.assign(place, { checked: !!cell.checked }))
        case "slider":
            // One pixel higher, because it has one more above and below for the pointer.
            return sliderType.createObject(box, Object.assign(place, { y: 11, value: cell.value }))
        case "segments":
            return segmentsType.createObject(box, Object.assign(place, { options: cell.options, currentIndex: cell.current }))
        case "sideItem":
            return sideItemType.createObject(box, Object.assign(place, { text: cell.text, symbol: cell.icon, checked: !!cell.checked }))
        case "select":
            return selectType.createObject(box, Object.assign(place, { text: cell.text }))
        case "keys":
            return keysType.createObject(box, Object.assign(place, {
                keys: cell.keys || [], message: cell.message || "", recording: !!cell.recording }))
        case "swatch":
            return swatchType.createObject(box, Object.assign(place, { checked: !!cell.checked, anyColor: !cell.color },
                cell.color ? { tone: cell.color } : {}))
        case "tile":
            return tileType.createObject(box, Object.assign(place, { text: cell.text, note: cell.note, symbol: cell.icon }))
        case "card":
            return cardType.createObject(box, Object.assign(place, { text: cell.text, tone: cell.color, checked: !!cell.checked }))
        case "group": {
            const group = groupType.createObject(box, place)
            for (const entry of cell.rows) {
                const row = rowType.createObject(null, { title: entry.title, note: entry.note })
                group.rows.push(row)
                row.control.push(switchType.createObject(null, { text: entry.title, checked: !!entry.checked }))
            }
            return group
        }
        case "sheet":
            return sheetType.createObject(box, { x: 18, y: 12, width: cell.width - 12, height: cell.height - 6 })
        }
    }

    Component.onCompleted: {
        const states = ["rest", "hover", "pressed", "focus", "disabled"], created = {}
        let row = 0
        for (const cell of cells) {
            for (const state of cell.states || ["rest"]) {
                const column = cell.span ? cell.column || 0 : states.indexOf(state)
                const box = frameType.createObject(root, {
                    x: column * 240, y: row * 64, width: (cell.columns || 1) * 240, height: (cell.span || 1) * 64 })
                if (!cell.framed) {
                    box.color = "transparent"
                }
                const control = create(cell, box)
                control.enabled = state !== "disabled"
                created[cell.id + "/" + state] = control
            }
            if (!cell.keepRow) {
                row += cell.span || 1
            }
        }
        controls = created
    }
}
