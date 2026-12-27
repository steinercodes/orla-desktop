pragma Singleton
import QtQml

// What the bar and the dock show of the computer, on the button of the quick panel.
QtObject {
    readonly property list<string> all: {
        const known = [NetworkNames.stateSymbol, Sound.available ? SoundNames.volume(Sound.output) : ""].filter(symbol => symbol !== "")
        return known.length > 0 ? known : ["sliders"]
    }
}
