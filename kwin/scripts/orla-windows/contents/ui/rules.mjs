// Where windows go: the rules of wm in design/orla-janelas.js and of dragWin() in design/Main.dc.html. Nothing here knows
// KWin, so that a test compares every rule with the prototype.
//
// A place is a part of the work area, as [x, y, width, height] from 0 to 1. A rectangle is { x, y, width, height }.

export const maximized = "maximized"
export const left = [0, 0, .5, 1]
export const right = [.5, 0, .5, 1]
const topLeft = [0, 0, .5, .5]
const topRight = [.5, 0, .5, .5]
const bottomLeft = [0, .5, .5, .5]
const bottomRight = [.5, .5, .5, .5]

// The divisions of the panel of layouts.
export const layouts = [
    [left, right],
    [[0, 0, 2 / 3, 1], [2 / 3, 0, 1 / 3, 1]],
    [[0, 0, 1 / 3, 1], [1 / 3, 0, 2 / 3, 1]],
    [[0, 0, 1 / 3, 1], [1 / 3, 0, 1 / 3, 1], [2 / 3, 0, 1 / 3, 1]],
    [left, topRight, bottomRight],
    [topLeft, topRight, bottomLeft, bottomRight]
]

// How near to an edge the pointer has to be, and how far from a corner that still counts as the corner.
const sideReach = 14
const topReach = 12
const cornerReach = 130
// Two places closer than this are the same one, and two edges closer than this are a common one.
const samePlace = .02
const sameEdge = .012
// No window gets narrower than this when the one beside it grows.
const smallest = .2
// The part of the area, in each direction, of a window whose own size nobody knows.
const usual = 2 / 3

const clamp = (value, low, high) => Math.max(low, Math.min(high, value))

// The rectangle of a place. The gap between windows is the one that the work area already has around it.
export function zone(area, gap, [x, y, width, height]) {
    return {
        x: Math.round(area.x + x * (area.width + gap)),
        y: Math.round(area.y + y * (area.height + gap)),
        width: Math.round(width * (area.width + gap) - gap),
        height: Math.round(height * (area.height + gap) - gap)
    }
}

// The place that a dragged window takes when the pointer is here, or null.
export function placeUnder(pointer, screen) {
    const x = pointer.x - screen.x
    const y = pointer.y - screen.y
    const atLeft = x < sideReach
    if (atLeft || x > screen.width - sideReach) {
        return y < cornerReach ? (atLeft ? topLeft : topRight)
            : y > screen.height - cornerReach ? (atLeft ? bottomLeft : bottomRight)
            : atLeft ? left : right
    }
    return y < topReach ? maximized : null
}

// For a window that does not get as small as its place: it grows from there without leaving the screen.
export function fit(rect, minimum, area) {
    const width = Math.max(rect.width, minimum.width)
    const height = Math.max(rect.height, minimum.height)
    return {
        x: Math.max(area.x, Math.min(rect.x, area.x + area.width - width)),
        y: Math.max(area.y, Math.min(rect.y, area.y + area.height - height)),
        width: width,
        height: height
    }
}

// For a window that was never seen without a place, as one that opened maximized.
export function middle(area) {
    const width = Math.round(area.width * usual)
    const height = Math.round(area.height * usual)
    return {
        x: area.x + Math.round((area.width - width) / 2),
        y: area.y + Math.round((area.height - height) / 2),
        width: width,
        height: height
    }
}

// For a window without a place, when the work area is another one.
export function keepInside(rect, area) {
    const width = Math.min(rect.width, area.width)
    const height = Math.min(rect.height, area.height)
    return {
        x: clamp(rect.x, area.x, area.x + area.width - width),
        y: clamp(rect.y, area.y, area.y + area.height - height),
        width: width,
        height: height
    }
}

function areSame(one, other) {
    return one.every((value, i) => Math.abs(value - other[i]) < samePlace)
}

// What a person may still want to fill after a window took a place. "rest" are the other places of the chosen layout, or
// null when there was none: then only a half of the screen leaves the other one.
export function spaceLeft(place, rest, taken) {
    const others = rest ?? (areSame(place, left) ? [right] : areSame(place, right) ? [left] : [])
    return others.filter(other => !areSame(other, place) && !taken.some(one => areSame(one, other)))
}

// The places of so many windows. The last row has fewer windows, and they fill it.
export function grid(count) {
    if (count === 1) {
        return [maximized]
    }
    const columns = Math.ceil(Math.sqrt(count))
    const rows = Math.ceil(count / columns)
    return Array.from({ length: count }, (_, i) => {
        const row = Math.floor(i / columns)
        const inRow = row === rows - 1 ? count - row * columns : columns
        return [(i - row * columns) / inRow, row / rows, 1 / inRow, 1 / rows]
    })
}

// Side by side, only the first four.
export function columns(count) {
    const shown = Math.min(count, 4)
    return shown < 2 ? grid(count) : Array.from({ length: shown }, (_, i) => [i / shown, 0, 1 / shown, 1])
}

// One over the other, each a little lower and to the right. From the one behind to the one in front.
export function cascade(area, sizes) {
    return sizes.map((size, i) => {
        const width = Math.min(size.width, area.width - 60)
        const height = Math.min(size.height, area.height - 60)
        return {
            x: Math.round(area.x + 24 + (i * 34) % Math.max(40, area.width - width - 30)),
            y: Math.round(area.y + 12 + (i * 34) % Math.max(40, area.height - height - 12)),
            width: width,
            height: height
        }
    })
}

// Those where another window can be.
export function innerEdges([x, y, width, height]) {
    return [
        ...(x > .01 ? ["left"] : []),
        ...(x + width < .99 ? ["right"] : []),
        ...(y > .01 ? ["top"] : []),
        ...(y + height < .99 ? ["bottom"] : [])
    ]
}

// All places after one edge of a window moves by "delta": those that share the edge follow it. "minimums" are the
// smallest [width, height] of each window, as parts of the work area.
export function divide(places, moved, edge, delta, minimums = []) {
    const axis = edge === "left" || edge === "right" ? 0 : 1
    const size = axis + 2
    const end = place => place[axis] + place[size]
    const own = places[moved]
    const at = edge === "left" || edge === "top" ? own[axis] : end(own)
    const isAt = value => Math.abs(value - at) < sameEdge
    const numbers = places.map((_, i) => i)
    const before = numbers.filter(i => isAt(end(places[i])))
    const after = numbers.filter(i => isAt(places[i][axis]))
    const least = i => Math.max(smallest, minimums[i]?.[axis] ?? 0)
    const low = Math.max(smallest, ...before.map(i => places[i][axis] + least(i)))
    const high = Math.min(1 - smallest, ...after.map(i => end(places[i]) - least(i)))
    // Where there was less room than that already, the edge only does not get worse.
    const line = clamp(at + delta, Math.min(low, at), Math.max(high, at))
    return places.map((place, i) => {
        const result = place.slice()
        if (before.includes(i)) {
            result[size] = line - place[axis]
        }
        if (after.includes(i)) {
            result[axis] = line
            result[size] = end(place) - line
        }
        return result
    })
}
