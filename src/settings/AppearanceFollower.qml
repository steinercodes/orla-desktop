import QtQuick
import Orla
import Orla.Settings

// Keeps Theme equal to the stored appearance. Every program creates one.
Item {
    Binding { target: Theme; property: "dark"; value: Appearance.dark }
    Binding { target: Theme; property: "accentId"; value: Appearance.accent }
    Binding { target: Theme; property: "customAccent"; value: Appearance.customAccent }
    Binding { target: Theme; property: "fontId"; value: Appearance.font }
    Binding { target: Theme; property: "glassAmount"; value: Appearance.glass }
    Binding { target: Theme; property: "textScale"; value: Appearance.textScale }
    Binding { target: Theme; property: "windowRadius"; value: Appearance.windowRadius }
    Binding { target: Theme; property: "motionRequested"; value: Appearance.motion }
    Binding { target: Theme; property: "highContrast"; value: Appearance.highContrast }
    Binding { target: Theme; property: "strongFocus"; value: Appearance.strongFocus }
    Binding { target: Theme; property: "powerSaving"; value: Appearance.powerSaving }
}
