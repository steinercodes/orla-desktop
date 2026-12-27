#include "discs.h"

#include "pending_call.h"
#include "process.h"

#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QDir>
#include <QFileInfo>
#include <QQmlEngine>
#include <QStorageInfo>
#include <QtConcurrentRun>

#include <algorithm>
#include <limits>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.UDisks2"_L1;
constexpr auto driveInterface = "org.freedesktop.UDisks2.Drive"_L1;
constexpr auto blockInterface = "org.freedesktop.UDisks2.Block"_L1;
constexpr auto filesystemInterface = "org.freedesktop.UDisks2.Filesystem"_L1;
constexpr auto encryptedInterface = "org.freedesktop.UDisks2.Encrypted"_L1;
constexpr auto none = "/"_L1; // An object path always has something.
// The service may ask the person for a permission.
constexpr int patience = 5 * 60 * 1000;
// All that is still in the memory has to be written first, and a slow disc takes its time.
constexpr int endless = std::numeric_limits<int>::max();
constexpr qint64 settling = 700;     // Milliseconds. The parts of a drive appear one after the other.
constexpr qint64 formatless = 2'500; // Only after this does a drive without anything to open count as one.
constexpr qsizetype longestName = 40;

QString fromFileName(const QByteArray &name)
{
    return QFile::decodeName(name.endsWith('\0') ? name.chopped(1) : name);
}

// Where this computer itself lives, also when that is a drive that could be taken out.
bool isOfTheSystem(const QString &folder)
{
    const QString home = QDir::homePath();
    return folder == "/"_L1 || folder == home || home.startsWith(folder + u'/') ||
           folder.section(u'/', 0, 1) == "/boot"_L1 || folder.section(u'/', 0, 1) == "/efi"_L1 || folder == "/usr"_L1 ||
           folder == "/var"_L1;
}

QHash<QString, qint64> freeIn(const QStringList &folders)
{
    QHash<QString, qint64> found;
    for (const QString &folder : folders) {
        if (const QStorageInfo info(folder); info.isValid() && info.isReady()) {
            found.insert(folder, info.bytesAvailable());
        }
    }
    return found;
}
} // namespace

Discs::Discs(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_tree(bus, service, "/org/freedesktop/UDisks2"_L1, nullptr, ObjectTree::Start::ByAsking)
{
    qDBusRegisterMetaType<QByteArrayList>();
    m_time.start();
    m_settling.setSingleShot(true);
    connect(&m_settling, &QTimer::timeout, this, &Discs::read);
    connect(&m_tree, &ObjectTree::changed, this, &Discs::read);
}

Discs *Discs::create(QQmlEngine *engine, QJSEngine *)
{
    return new Discs(QDBusConnection::systemBus(), engine);
}

QString Discs::nameOf(const QString &label, const QString &kind, qint64 size)
{
    // Of any program that made the disc, so without lines and marks that change the text around it.
    QString name = label.simplified();
    name.removeIf([](QChar character) { return !character.isPrint(); });
    if (!name.isEmpty()) {
        return name.left(longestName);
    }
    if (kind == "optical"_L1) {
        return tr("CD or DVD");
    }
    // As the boxes have it, where a gigabyte has a thousand megabytes.
    const double gigabytes = static_cast<double>(size) / 1e9;
    const QString much = gigabytes >= 1000 ? tr("%1 TB").arg(std::round(gigabytes / 100) / 10)
                         : gigabytes >= 1  ? tr("%1 GB").arg(std::round(gigabytes))
                                           : tr("%1 MB").arg(std::round(gigabytes * 1000));
    return kind == "card"_L1 ? tr("Card of %1").arg(much) : tr("Disc of %1").arg(much);
}

QString Discs::kindOf(const QString &drive) const
{
    const auto value = [this, &drive](const QString &name) { return m_tree.value(drive, driveInterface, name); };
    if (value(u"Optical"_s).toBool()) {
        return u"optical"_s;
    }
    const QStringList media = value(u"MediaCompatibility"_s).toStringList() + QStringList{value(u"Media"_s).toString()};
    const bool isCard = std::ranges::any_of(media, [](const QString &one) { return one.startsWith("flash"_L1); }) ||
                        value(u"ConnectionBus"_s) == "sdio"_L1;
    return isCard ? u"card"_s : u"disc"_s;
}

// The disc inside of one that has a password, once it is unlocked.
QString Discs::clearOf(const QString &block) const
{
    const auto clear = m_tree.value(block, encryptedInterface, u"CleartextDevice"_s).value<QDBusObjectPath>().path();
    return clear == none ? QString() : clear;
}

QString Discs::folderOf(const QString &filesystem) const
{
    const auto places = qdbus_cast<QByteArrayList>(m_tree.value(filesystem, filesystemInterface, u"MountPoints"_s));
    return places.isEmpty() ? QString() : fromFileName(places.constFirst());
}

Disc Discs::describe(const QString &block, const QString &drive) const
{
    const bool hasPassword = m_tree.has(block, encryptedInterface);
    const QString files = hasPassword ? clearOf(block) : block;
    const qint64 size = m_tree.value(block, blockInterface, u"Size"_s).toLongLong();
    const QString kind = kindOf(drive);
    const QString folder = folderOf(files);
    return {.id = block,
            .drive = drive,
            .name = nameOf(m_tree.value(files, blockInterface, u"IdLabel"_s).toString(), kind, size),
            .kind = kind,
            .state = files.isEmpty()    ? u"locked"_s
                     : folder.isEmpty() ? u"closed"_s
                                        : u"open"_s,
            .step = m_steps.value(drive, m_steps.value(block)),
            .folder = folder,
            .size = size,
            .free = folder.isEmpty() ? -1 : m_free.value(folder, -1)};
}

QList<Disc> Discs::list()
{
    QMap<QString, QStringList> blocks; // By drive.
    for (const QString &block : m_tree.paths(blockInterface)) {
        blocks[m_tree.value(block, blockInterface, u"Drive"_s).value<QDBusObjectPath>().path()].append(block);
    }
    QList<Disc> found;
    const qint64 now = m_time.elapsed();
    qint64 wait = 0;
    const QStringList drives = m_tree.paths(driveInterface);
    m_since.removeIf([&drives](const auto &one) { return !drives.contains(one.key()); });
    for (const QString &drive : drives) {
        const qint64 size = m_tree.value(drive, driveInterface, u"Size"_s).toLongLong();
        const QStringList parts = blocks.value(drive);
        const bool leaves = m_tree.value(drive, driveInterface, u"Removable"_s).toBool() && size > 0 &&
                            m_tree.value(drive, driveInterface, u"MediaAvailable"_s).toBool() &&
                            std::ranges::none_of(parts, [this](const QString &block) {
                                const QString folder = folderOf(block);
                                return m_tree.value(block, blockInterface, u"HintSystem"_s).toBool() ||
                                       (!folder.isEmpty() && isOfTheSystem(folder));
                            });
        if (!leaves) {
            m_since.remove(drive);
            continue;
        }
        const qint64 age = now - *m_since.tryInsert(drive, m_begun ? now : now - formatless).iterator;
        const qsizetype before = found.size();
        for (const QString &block : parts) {
            const auto value = [this, &block](const QString &name) {
                return m_tree.value(block, blockInterface, name);
            };
            // The inside of one with a password is that same disc.
            const bool isInside = value(u"CryptoBackingDevice"_s).value<QDBusObjectPath>().path() != none;
            if (!value(u"HintIgnore"_s).toBool() && !isInside &&
                (m_tree.has(block, filesystemInterface) || m_tree.has(block, encryptedInterface))) {
                found.append(describe(block, drive));
            }
        }
        if (found.size() == before) {
            if (age >= formatless) {
                const QString kind = kindOf(drive);
                found.append({.id = drive,
                              .drive = drive,
                              .name = nameOf({}, kind, size),
                              .kind = kind,
                              .state = u"unknown"_s,
                              .step = m_steps.value(drive),
                              .size = size});
            } else {
                wait = std::max(wait, formatless - age);
            }
        } else if (age < settling) {
            wait = std::max(wait, settling - age);
        }
    }
    if (wait > 0) {
        m_settling.start(static_cast<int>(wait));
    }
    return found;
}

void Discs::read()
{
    if (!m_tree.isAvailable()) {
        // It says nothing about the discs themselves.
        const bool had = !m_all.isEmpty();
        m_all.clear();
        m_steps.clear();
        m_since.clear();
        m_greeted.clear();
        m_ejected.clear();
        m_torn.clear();
        m_begun = false;
        giveUp();
        if (had) {
            Q_EMIT changed();
        }
        return;
    }
    const QList<Disc> before = std::exchange(m_all, list());
    if (!std::exchange(m_begun, true)) {
        for (const Disc &one : std::as_const(m_all)) {
            m_greeted.insert(one.drive);
        }
        Q_EMIT changed();
        return;
    }
    if (before != m_all) {
        Q_EMIT changed();
    }
    compare(before);
    greet();
    // Another disc may take the folder of one that left.
    m_free.removeIf([this](const auto &one) { return !std::ranges::contains(m_all, one.key(), &Disc::folder); });
    if (std::ranges::any_of(std::as_const(m_all), [this](const Disc &one) {
            return !one.folder.isEmpty() && !m_free.contains(one.folder);
        })) {
        measure();
    }
    if (!m_locked.isEmpty() && !std::ranges::contains(m_all, m_locked, &Disc::id)) {
        giveUp();
    }
}

void Discs::compare(const QList<Disc> &before)
{
    const auto isThere = [this](const QString &drive) { return std::ranges::contains(m_all, drive, &Disc::drive); };
    QSet<QString> told;
    for (const Disc &old : before) {
        const Disc now = disc(old.id);
        if (!old.folder.isEmpty() && now.folder.isEmpty() && !m_ejected.contains(old.drive)) {
            // Another program can close it too. Then its device is still there.
            const QString block = m_tree.has(old.id, encryptedInterface) ? clearOf(old.id) : old.id;
            const QByteArray device = m_tree.value(block, blockInterface, u"Device"_s).toByteArray();
            if (now.id.isEmpty() || !QFileInfo::exists(fromFileName(device))) {
                m_torn.insert(old.drive);
            }
        }
        if (isThere(old.drive) || told.contains(old.drive)) {
            continue;
        }
        told.insert(old.drive);
        m_greeted.remove(old.drive);
        m_steps.remove(old.drive);
        const bool lost = m_torn.remove(old.drive);
        if (!m_ejected.remove(old.drive)) {
            Q_EMIT left(old.drive, old.name, lost);
        }
    }
    m_steps.removeIf([this, &isThere](const auto &step) {
        return !isThere(step.key()) && !std::ranges::contains(m_all, step.key(), &Disc::id);
    });
}

// Once for each drive, when all of its parts are there.
void Discs::greet()
{
    for (const Disc &one : std::as_const(m_all)) {
        if (m_greeted.contains(one.drive) || m_time.elapsed() - m_since.value(one.drive) < settling) {
            continue;
        }
        m_greeted.insert(one.drive);
        QList<Disc> all = m_all;
        all.removeIf([&one](const Disc &other) { return other.drive != one.drive; });
        Q_EMIT arrived(one.drive, all);
    }
}

Disc Discs::disc(const QString &id) const
{
    const auto found = std::ranges::find(m_all, id, &Disc::id);
    return found == m_all.end() ? Disc() : *found;
}

QString Discs::lockedName() const
{
    return disc(m_locked).name;
}

void Discs::setStep(const QString &key, const QString &step)
{
    step.isEmpty() ? (void)m_steps.remove(key) : (void)m_steps.insert(key, step);
    read();
}

void Discs::open(const QString &id)
{
    const Disc wanted = disc(id);
    if (wanted.id.isEmpty() || !wanted.step.isEmpty() || wanted.state == "unknown"_L1) {
        return;
    }
    if (wanted.state == "open"_L1) {
        Q_EMIT opened(wanted.name, wanted.folder);
    } else if (wanted.state == "locked"_L1) {
        m_locked = id;
        m_wrong = m_checking = false;
        Q_EMIT asked();
    } else {
        mount(id);
    }
}

void Discs::mount(const QString &id, Access access)
{
    const QString files = m_tree.has(id, encryptedInterface) ? clearOf(id) : id;
    m_ejected.remove(disc(id).drive);
    setStep(id, u"opening"_s);
    QVariantMap options;
    if (access == Access::Read) {
        options.insert(u"options"_s, u"ro"_s);
    }
    whenAnswered(m_tree.call(files, filesystemInterface, u"Mount"_s, {options}, patience), this,
                 [this, id, access](const QDBusPendingCall &answer) {
                     const Disc now = disc(id);
                     setStep(id, {});
                     if (const QDBusPendingReply<QString> folder = answer; !folder.isError()) {
                         Q_EMIT opened(now.name, folder.value());
                         if (access == Access::Read) {
                             Q_EMIT openedToRead(now.name);
                         }
                     } else if (answer.error().name().endsWith("AlreadyMounted"_L1) && !now.folder.isEmpty()) {
                         Q_EMIT opened(now.name, now.folder);
                     } else if (access == Access::Full && answer.error().name().endsWith(".Failed"_L1) &&
                                !now.id.isEmpty()) {
                         // Linux does not write to a disc of Windows that was not closed, and still reads it.
                         mount(id, Access::Read);
                     } else {
                         fail(id, now.name, answer.error());
                     }
                 });
}

void Discs::unlock(const QString &password)
{
    const QString id = m_locked;
    if (id.isEmpty() || m_checking) {
        return;
    }
    m_checking = true;
    m_wrong = false;
    Q_EMIT asked();
    whenAnswered(m_tree.call(id, encryptedInterface, u"Unlock"_s, {password, QVariantMap()}, patience), this,
                 [this, id](const QDBusPendingCall &answer) {
                     const bool isWanted = m_checking && m_locked == id;
                     if (!answer.isError()) {
                         if (isWanted) {
                             giveUp();
                             enter(id);
                         } else {
                             // The person gave up meanwhile.
                             (void)m_tree.call(id, encryptedInterface, u"Lock"_s, {QVariantMap()}, patience);
                         }
                     } else if (isWanted) {
                         m_checking = false;
                         // The service has no error of its own for a password that is not the one.
                         m_wrong = answer.error().name().endsWith("Error.Failed"_L1);
                         if (m_wrong) {
                             Q_EMIT asked();
                         } else {
                             const QString name = lockedName();
                             giveUp();
                             fail(id, name, answer.error());
                         }
                     }
                 });
}

// It is unlocked now. The service may tell about its inside only after its answer.
void Discs::enter(const QString &id)
{
    if (disc(id).state == "locked"_L1) {
        connect(this, &Discs::changed, this, [this, id] { enter(id); }, Qt::SingleShotConnection);
    } else if (disc(id).state == "closed"_L1) {
        mount(id);
    }
}

void Discs::giveUp()
{
    m_checking = false;
    m_wrong = false;
    if (!m_locked.isEmpty()) {
        m_locked.clear();
        Q_EMIT asked();
    }
}

void Discs::eject(const QString &id)
{
    const Disc wanted = disc(id);
    if (wanted.id.isEmpty() || !wanted.step.isEmpty()) {
        return;
    }
    if (std::ranges::any_of(m_all,
                            [&wanted](const Disc &one) { return one.drive == wanted.drive && !one.step.isEmpty(); })) {
        return;
    }
    setStep(wanted.drive, u"ejecting"_s);
    leave(wanted.drive, wanted.name);
}

// One part after the other, and then the drive. Each answer leads to the next step.
void Discs::leave(const QString &drive, const QString &name)
{
    const auto next = [this, drive, name](const QString &folder) {
        return [this, drive, name, folder](const QDBusPendingCall &answer) {
            if (!answer.isError() || answer.error().name().endsWith("NotMounted"_L1)) {
                leave(drive, name);
            } else {
                m_ejected.remove(drive);
                fail(drive, name, answer.error(), folder);
            }
        };
    };
    if (!std::ranges::contains(m_all, drive, &Disc::drive)) {
        // It was pulled meanwhile, and the person knows.
        m_steps.remove(drive);
        return;
    }
    m_ejected.insert(drive);
    for (const Disc &one : std::as_const(m_all)) {
        if (one.drive != drive) {
            continue;
        }
        const bool hasPassword = m_tree.has(one.id, encryptedInterface);
        const QString files = hasPassword ? clearOf(one.id) : one.id;
        if (const QString folder = folderOf(files); !folder.isEmpty()) {
            whenAnswered(m_tree.call(files, filesystemInterface, u"Unmount"_s, {QVariantMap()}, endless), this,
                         next(folder));
            return;
        }
        if (hasPassword && !files.isEmpty()) {
            whenAnswered(m_tree.call(one.id, encryptedInterface, u"Lock"_s, {QVariantMap()}, patience), this, next({}));
            return;
        }
    }
    takeOut(drive, name);
}

void Discs::takeOut(const QString &drive, const QString &name)
{
    const auto value = [this](const QString &path, const QString &property) {
        return m_tree.value(path, driveInterface, property);
    };
    // Without energy, a reader of cards would not see the next card, and neither would another disc in the same box.
    const QString sibling = value(drive, u"SiblingId"_s).toString();
    const QStringList drives = m_tree.paths(driveInterface);
    const bool isAlone = sibling.isEmpty() || std::ranges::count_if(drives, [&](const QString &other) {
                                                  return value(other, u"SiblingId"_s) == sibling;
                                              }) == 1;
    const bool turnsOff = value(drive, u"CanPowerOff"_s).toBool() && kindOf(drive) == "disc"_L1 && isAlone;
    const auto done = [this, drive, name] {
        setStep(drive, {});
        Q_EMIT ejected(drive, name);
    };
    if (!turnsOff && !value(drive, u"Ejectable"_s).toBool()) {
        done(); // Everything is written, and there is nothing more to do.
        return;
    }
    whenAnswered(m_tree.call(drive, driveInterface, turnsOff ? u"PowerOff"_s : u"Eject"_s, {QVariantMap()}, endless),
                 this, [this, drive, name, done](const QDBusPendingCall &answer) {
                     // It may leave before the answer arrives.
                     if (!answer.isError() || answer.error().type() == QDBusError::UnknownObject) {
                         done();
                     } else {
                         m_ejected.remove(drive);
                         fail(drive, name, answer.error());
                     }
                 });
}

void Discs::fail(const QString &key, const QString &name, const QDBusError &error, const QString &folder)
{
    setStep(key, {});
    const QString kind = error.name().section(u'.', -1);
    if (kind == "NotAuthorizedDismissed"_L1) {
        return; // The person gave up.
    }
    const bool isBusy = kind == "DeviceBusy"_L1;
    const QString reason = isBusy                                                                ? u"busy"_s
                           : kind.startsWith("NotAuthorized"_L1)                                 ? u"refused"_s
                           : kind == "Failed"_L1 && std::ranges::contains(m_all, key, &Disc::id) ? u"unreadable"_s
                                                                                                 : u"other"_s;
    Q_EMIT failed(name, reason, isBusy ? programsIn(folder).join(", "_L1) : QString());
}

void Discs::measure()
{
    QStringList folders;
    for (const Disc &one : std::as_const(m_all)) {
        if (!one.folder.isEmpty()) {
            folders.append(one.folder);
        }
    }
    if (folders.isEmpty()) {
        return;
    }
    // Not here: a disc with a defect may take long to answer.
    QtConcurrent::run(freeIn, folders).then(this, [this](const QHash<QString, qint64> &found) {
        if (m_free != found) {
            m_free = found;
            read();
        }
    });
}
} // namespace Orla
