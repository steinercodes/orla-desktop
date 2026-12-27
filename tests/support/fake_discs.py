"""An invented UDisks2, with only what Orla uses of it. A disc that is opened is an empty folder of this program."""

from pathlib import Path
import shutil
import tempfile

from gi.repository import GLib

from fake_objects import LATER, FakeError, FakeObjects

ROOT = "/org/freedesktop/UDisks2"
ERROR = "org.freedesktop.UDisks2.Error."
NONE = "/"
OPTIONS = ("a{sv}",)

# What tells the kinds of drives apart.
KINDS = {
    "stick": {"ConnectionBus": "usb", "MediaCompatibility": ["thumb"], "Ejectable": True, "CanPowerOff": True},
    "usb": {"ConnectionBus": "usb", "CanPowerOff": True},
    "card": {"ConnectionBus": "usb", "Media": "flash_sd", "MediaCompatibility": ["flash_sd"], "Ejectable": True, "CanPowerOff": True},
    "optical": {"ConnectionBus": "ata", "Media": "optical_cd", "MediaCompatibility": ["optical_cd"], "Optical": True, "Ejectable": True},
    "fixed": {"MediaRemovable": False, "Removable": False},
}


def file_name(path):
    return list(str(path).encode() + b"\0")


class FakeDiscs(FakeObjects):
    """Orders: "put ID KIND SIZE VOLUME...", with a volume as "LABEL", "encrypted:LABEL", "hidden:LABEL" or "raw:"; "pull ID";
    "busy ID", "free ID"; "refuse"; "dirty ID", which only opens to read, and "damaged ID"; "slow SECONDS" for what comes after it; "open ID" and "close ID", as another program does."""

    name = "org.freedesktop.UDisks2"
    root = ROOT
    interfaces = {
        name + ".Drive": {
            "properties": {"Vendor": "s", "Model": "s", "Media": "s", "MediaCompatibility": "as", "MediaAvailable": "b",
                           "MediaRemovable": "b", "Removable": "b", "Ejectable": "b", "CanPowerOff": "b", "Optical": "b",
                           "ConnectionBus": "s", "SiblingId": "s", "Size": "t"},
            "methods": {"Eject": (OPTIONS, ()), "PowerOff": (OPTIONS, ())}},
        name + ".Block": {
            "properties": {"Device": "ay", "Drive": "o", "Size": "t", "IdUsage": "s", "IdType": "s", "IdLabel": "s", "HintIgnore": "b",
                           "HintSystem": "b", "ReadOnly": "b", "CryptoBackingDevice": "o"}},
        name + ".Filesystem": {
            "properties": {"MountPoints": "aay"}, "methods": {"Mount": (OPTIONS, ("s",)), "Unmount": (OPTIONS, ())}},
        name + ".Encrypted": {
            "properties": {"CleartextDevice": "o"}, "methods": {"Unlock": (("s", "a{sv}"), ("o",)), "Lock": (OPTIONS, ())}},
    }
    # Of the discs that have one. It exists only here.
    PASSWORD = "mar-aberto"

    def __init__(self, connection, report):
        super().__init__(connection)
        self.report = report
        self.folder = Path(tempfile.mkdtemp(prefix="orla-fake-discs-"))
        self.devices = self.folder / "dev"
        self.devices.mkdir()
        self.labels = {}
        self.busy = set()
        self.refuses = False
        self.dirty = set()
        self.damaged = set()
        self.seconds = 0

    def close(self):
        shutil.rmtree(self.folder)

    def drive(self, disc):
        return f"{ROOT}/drives/{disc}"

    def blocks(self, disc):
        return [path for path in self.objects if path.startswith(f"{ROOT}/block_devices/{disc}")]

    def put(self, disc, kind, size, *volumes):
        self.add(self.drive(disc), Drive={
            "Vendor": "Orla", "Model": "Disco de teste", "Media": "", "MediaCompatibility": [], "MediaAvailable": int(size) > 0,
            "MediaRemovable": True, "Removable": True, "Ejectable": False, "CanPowerOff": False, "Optical": False,
            "ConnectionBus": "", "SiblingId": "", "Size": int(size)} | KINDS[kind])
        self.add_block(disc, disc, size, "", "", "")
        for number, volume in enumerate(volumes, 1):
            usage, _, label = volume.rpartition(":")
            path = f"{disc}{number}"
            share = int(size) // len(volumes)
            if usage == "encrypted":
                self.add_block(path, disc, share, "crypto", "crypto_LUKS", "", Encrypted={"CleartextDevice": NONE})
                self.labels[path] = label
            elif usage == "raw":
                self.add_block(path, disc, share, "", "", "")
            else:
                self.add_block(path, disc, share, "filesystem", "vfat", label, hidden=usage == "hidden", system=kind == "fixed",
                               Filesystem={"MountPoints": []})

    def add_block(self, name, disc, size, usage, kind, label, hidden=False, system=False, backing=NONE, **more):
        (self.devices / name).touch()
        return self.add(f"{ROOT}/block_devices/{name}", Block={
            "Device": file_name(self.devices / name), "Drive": self.drive(disc), "Size": int(size), "IdUsage": usage, "IdType": kind, "IdLabel": label,
            "HintIgnore": hidden, "HintSystem": system, "ReadOnly": False, "CryptoBackingDevice": backing}, **more)

    def pull(self, disc):
        """The computer knows it first, and only then the service, which closes what was open."""
        blocks = self.blocks(disc)[::-1]
        for path in blocks:
            (self.devices / self.short(path)).unlink()
        for path in blocks:
            if self.name + ".Filesystem" in self.objects[path] and self.get(path, "Filesystem", "MountPoints"):
                self.unmount(path)
        for path in blocks + [self.drive(disc)]:
            self.remove(path)

    def obey(self, order, *arguments):
        match order:
            case "put":
                self.put(*arguments)
            case "pull":
                self.pull(*arguments)
            case "busy":
                self.busy.add(arguments[0])
            case "free":
                self.busy.discard(arguments[0])
            case "refuse":
                self.refuses = True
            case "dirty":
                self.dirty.add(arguments[0])
            case "damaged":
                self.damaged.add(arguments[0])
            case "slow":
                self.seconds = float(arguments[0])
            case "open":
                self.mount(f"{ROOT}/block_devices/{arguments[0]}")
            case "close":
                self.unmount(f"{ROOT}/block_devices/{arguments[0]}")
            case _:
                raise ValueError(order)

    def short(self, path):
        return path.rsplit("/", 1)[1]

    def take(self, what, path):
        self.report(what, self.short(path))
        if self.refuses:
            raise FakeError(ERROR + "NotAuthorizedDismissed")

    def later(self, invocation, work, signature=""):
        """Answers after the time of "slow"."""
        def answer():
            result = work()
            invocation.return_value(GLib.Variant(f"({signature})", (result,)) if signature else None)
            return GLib.SOURCE_REMOVE
        if self.seconds:
            GLib.timeout_add(int(self.seconds * 1000), answer)
        else:
            answer()
        return LATER

    def mount(self, path):
        folder = self.folder / (self.get(path, "Block", "IdLabel") or self.short(path))
        folder.mkdir(exist_ok=True)
        self.change(path, "Filesystem", MountPoints=[file_name(folder)])
        return str(folder)

    def unmount(self, path):
        """As the real one, it also takes the folder away, unless the test has put something there."""
        folder = self.folder / (self.get(path, "Block", "IdLabel") or self.short(path))
        self.change(path, "Filesystem", MountPoints=[])
        if folder.exists() and not any(folder.iterdir()):
            folder.rmdir()

    def Filesystem_Mount(self, path, options, invocation, **_from):
        to_read = options.get("options") == "ro"
        self.take("mount to read" if to_read else "mount", path)
        if self.get(path, "Filesystem", "MountPoints"):
            raise FakeError(ERROR + "AlreadyMounted")
        if self.short(path) in self.damaged or self.short(path) in self.dirty and not to_read:
            raise FakeError(ERROR + "Failed", "Error mounting: wrong fs type, bad option, bad superblock")
        return self.later(invocation, lambda: self.mount(path), "s")

    def Filesystem_Unmount(self, path, _options, invocation, **_from):
        self.take("unmount", path)
        if self.short(path) in self.busy:
            raise FakeError(ERROR + "DeviceBusy")
        return self.later(invocation, lambda: self.unmount(path))

    def Encrypted_Unlock(self, path, password, _options, **_from):
        # The password itself never leaves this method.
        self.take("unlock", path)
        if password != self.PASSWORD:
            raise FakeError(ERROR + "Failed", "Error unlocking the device: Incorrect passphrase")
        clear = self.add_block(self.short(path) + "clear", self.short(self.get(path, "Block", "Drive")),
                               self.get(path, "Block", "Size"), "filesystem", "ext4", self.labels[self.short(path)], backing=path,
                               Filesystem={"MountPoints": []})
        self.change(path, "Encrypted", CleartextDevice=clear)
        return (clear,)

    def Encrypted_Lock(self, path, _options, **_from):
        self.take("lock", path)
        clear = self.get(path, "Encrypted", "CleartextDevice")
        self.change(path, "Encrypted", CleartextDevice=NONE)
        self.remove(clear)

    def Drive_Eject(self, path, _options, **_from):
        self.take("eject", path)
        disc = self.short(path)
        for block in self.blocks(disc)[1:]:
            self.remove(block)
        self.change(path, "Drive", MediaAvailable=False, Size=0)

    def Drive_PowerOff(self, path, _options, invocation, **_from):
        self.take("power-off", path)
        # The answer comes before the drive goes away, as in the real one.
        invocation.return_value(None)
        self.pull(self.short(path))
        return LATER
