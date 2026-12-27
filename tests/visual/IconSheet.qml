import QtQuick
import Orla

// The same places as icons.html.
Rectangle {
    id: sheet

    required property var cells

    width: 800
    height: 512
    color: Theme.sheet

    // Some icons have white parts, which would not be seen over the sheet.
    Rectangle { width: 800; height: 128; color: Theme.ink }
    Component { id: iconType; AppIcon { iconSize: 48 } }
    Component { id: symbolType; Icon {} }
    Component { id: buttonType; Button { text: ""; width: 100 } }
    Component { id: fieldType; TextField { width: 100 } }
    Component { id: switchType; Switch {} }

    Component.onCompleted: {
        for (const [id, cell] of Object.entries(cells)) {
            const [kind, name] = id.split("/")
            const place = { x: cell[0] + 8, y: cell[1] + 8 }
            if (kind === "icon") {
                iconType.createObject(sheet, Object.assign(place, { name: name }))
            } else if (kind === "outline") {
                ({ button: buttonType, field: fieldType, switch: switchType })[name].createObject(sheet, place)
            } else {
                symbolType.createObject(sheet, Object.assign(place, { name: name, iconSize: kind === "symbol" ? 18 : 15 }))
            }
        }
    }
}
