import Orla
import Orla.Files

// What the properties are about, beside of its name.
FilePicture {
    required property var entries

    implicitWidth: Theme.dialogPictureSize
    implicitHeight: Theme.dialogPictureSize
    entry: entries[0] ?? Places.entryOf("")
    iconSize: Theme.dialogPictureSize
    pictureWidth: Theme.dialogPictureSize
    pictureHeight: Theme.dialogPictureSize
    whole: true
}
