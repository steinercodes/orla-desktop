import Orla.Services
import Orla.Settings

Section {
    name: "home"
    title: qsTr("Start")
    note: qsTr("A summary of this computer")
    symbol: "home"
    head: HomeHead {}
    groups: [
        {
            title: qsTr("Quick"),
            rows: [
                Object.assign(toggle(qsTr("Dark mode"), "", Appearance.dark, on => Appearance.dark = on), { symbol: "moon" }),
                Object.assign(toggle(qsTr("Do not disturb"), qsTr("Notices arrive in silence"), NoticePreferences.quiet,
                    on => NoticePreferences.quiet = on), { symbol: "bellOff" }),
                Object.assign(toggle(qsTr("Night light"), qsTr("Warm tones now"), NightLight.now, on => NightLight.now = on), { symbol: "sun" }),
                Object.assign(toggle(qsTr("Save energy"), qsTr("Turns off glass and animations"), PowerMode.mode === "saver",
                    on => PowerMode.mode = on ? "saver" : "balanced"), { symbol: "power" })
            ]
        }
    ]
}
