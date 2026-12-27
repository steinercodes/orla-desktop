pragma ComponentBehavior: Bound
import QtQml
import QtQuick
import Orla
import Orla.Portal
import Orla.Settings
import Orla.Surfaces

// Everything that the portal shows: one question at a time, and what is shared for as long as it is.
QtObject {
    id: root

    required property ConsentQueue consent
    required property Choices choices
    required property ActiveShares shares
    required property SharedAppearance appearance

    property AppearanceFollower follower: AppearanceFollower {}
    readonly property list<QtObject> bindings: [
        Binding { target: Theme; property: "blurAvailable"; value: BlurCapability.available },
        Binding { target: root.appearance; property: "dark"; value: Theme.dark },
        Binding { target: root.appearance; property: "accent"; value: Theme.accent },
        Binding { target: root.appearance; property: "highContrast"; value: Theme.highContrast },
        Binding { target: root.appearance; property: "reducedMotion"; value: !Theme.motionEnabled }
    ]
    property ConsentWindow question: ConsentWindow {
        consent: root.consent
        choices: root.choices
    }
    property SharingWindow sharing: SharingWindow {
        shares: root.shares
        place: () => root.choices.place()
    }
}
