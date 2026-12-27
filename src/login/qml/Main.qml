pragma ComponentBehavior: Bound
import QtQuick
import Orla.Login
import Orla.Settings

// A window for each monitor, with the same conversation.
QtObject {
    id: root

    property LoginContent content: LoginContent {}
    // With the names of src/lock/package/contents/lockscreen/config.xml. It belongs to no person: the preferences of each
    // one are in files that nobody else reads.
    readonly property var appearance: ({
        Wallpaper: Wallpapers.picture(Wallpapers.ids[0], false).toString(), Blur: 0, Clock: "center", Hours24: true, Dark: false,
        Accent: "mare", CustomAccent: "", Font: "onest", TextScale: 100, HighContrast: false, ReducedMotion: false,
        PowerSaving: false, FaceSymbol: "", FacePicture: "", FaceAccent: "mare"
    })
    // Nobody is there for a while: the monitors rest until the first key.
    property IdleScreen idle: IdleScreen { time: 5 * 60000 }
    property Instantiator windows: Instantiator {
        // Without any monitor, Qt keeps one that has no name.
        model: Application.screens.filter(screen => screen.name !== "").map(screen => screen.name)

        LoginWindow {
            required property int index
            required property string modelData

            output: modelData
            first: index === 0
            told: root.content
            preferences: root.appearance
        }
    }
}
