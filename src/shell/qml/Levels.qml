import QtQml
import Orla.Services
import Orla.Shell

// What the keys and the wheel do: nudge() of design/orla-aparelhos.js. The meter then shows the result, also when there
// is nothing to change.
QtObject {
    id: root

    required property MeterWindow meter

    function between(value, least) {
        return Math.max(least, Math.min(100, value))
    }
    function stepVolume(step) {
        if (Sound.output.id !== "") {
            Sound.volume = between(Sound.volume + step, 0)
            Sound.play("volume")
        }
        meter.present("volume", "")
    }
    function toggleSound() {
        if (Sound.output.id !== "") {
            Sound.muted = !Sound.muted
        }
        meter.present("volume", "")
    }
    function toggleMicrophone() {
        if (Sound.input.id !== "") {
            Sound.inputMuted = !Sound.inputMuted
        }
        meter.present("microphone", "")
    }
    // Of the monitor with the window in use.
    function stepBrightness(step) {
        const light = Brightness.nearest(Shell.outputOf(Shell.activeWindow.id))
        if (light !== "") {
            Brightness.set(light, between(Brightness.of(light) + step, Brightness.least))
        }
        meter.present("brightness", light)
    }
}
