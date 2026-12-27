import QtQml
import Orla.Lock

// What the session tells the lock screen. Apart, so that a problem in it takes the cards away and nothing else.
QtObject {
    readonly property LockContent told: LockContent
}
