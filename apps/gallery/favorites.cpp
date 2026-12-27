#include "favorites.h"

#include "picture_file.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <sys/stat.h>

#include <optional>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qint64 mostBytes = qint64{16} * 1024 * 1024;
constexpr qsizetype longestPath = 4096;
constexpr auto ownBeginning = "orla:"_L1;
// Nobody brings something back from the trash after that long.
constexpr int daysOfPatience = 90;

std::optional<Favorites::Mark> markOf(const QString &path)
{
    struct stat facts{};
    if (::stat(QFile::encodeName(path).constData(), &facts) != 0 || !S_ISREG(facts.st_mode)) {
        return std::nullopt;
    }
    return Favorites::Mark{.file = facts.st_ino, .size = facts.st_size, .time = facts.st_mtim.tv_sec};
}

Favorites::Marks read(const QString &path)
{
    QFile file(path);
    Favorites::Marks result;
    if (!file.open(QIODevice::ReadOnly) || file.size() > mostBytes) {
        return result;
    }
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
    if (!document.isObject() && file.size() > 0) {
        // The next mark writes another one, and this one may still be of use to somebody.
        QFile::rename(path, path + ".damaged"_L1);
    }
    const QJsonArray all = document.object()["favorites"_L1].toArray();
    for (const auto &one : all) {
        const QJsonObject mark = one.toObject();
        const QString key = mark["path"_L1].toString();
        const bool isValid = (key.startsWith(u'/') || key.startsWith(ownBeginning)) && key.size() <= longestPath;
        if (isValid && result.size() < Favorites::most) {
            // A number in this format is not exact enough for that of a file.
            result.insert(key, {.file = mark["file"_L1].toString().toULongLong(),
                                .size = mark["size"_L1].toInteger(),
                                .time = mark["time"_L1].toInteger(),
                                .gone = QDate::fromString(mark["gone"_L1].toString(), Qt::ISODate)});
        }
    }
    return result;
}
} // namespace

Favorites::Favorites(QString file) : m_file(std::move(file)), m_marks(read(m_file)) {}

QString Favorites::usualFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/orla/favorites.json"_L1;
}

QString Favorites::keyOf(const QUrl &picture)
{
    return picture.isLocalFile() ? QDir::cleanPath(picture.toLocalFile())
                                 : ownBeginning + QFileInfo(picture.path()).completeBaseName();
}

bool Favorites::set(const QUrl &picture, bool favorite)
{
    const QString key = keyOf(picture);
    if (m_marks.contains(key) == favorite) {
        return true;
    }
    Marks next = m_marks;
    if (!favorite) {
        next.remove(key);
    } else if (next.size() >= most) {
        return false;
    } else {
        next.insert(key, picture.isLocalFile() ? markOf(key).value_or(Mark{}) : Mark{});
    }
    if (!store(next)) {
        return false;
    }
    m_marks = next;
    return true;
}

void Favorites::take(const Marks &marks)
{
    if (marks != m_marks) {
        m_marks = marks;
        (void)store(marks); // The next time it is followed again.
    }
}

Favorites::Followed Favorites::follow(const Marks &marks, const QList<FileEntry> &pictures, QDate today)
{
    Followed result;
    QList<std::pair<QString, Mark>> lost;
    for (const auto &[key, mark] : marks.asKeyValueRange()) {
        if (key.startsWith(ownBeginning)) {
            result.marks.insert(key, mark);
            continue;
        }
        if (const std::optional<Mark> now = markOf(key)) {
            result.marks.insert(key, *now);
            if (isPictureName(key)) {
                result.pictures.append(fileEntry(QFileInfo(key)));
            }
        } else {
            lost.append({key, mark});
        }
    }
    for (auto &[key, mark] : lost) {
        const auto found = std::ranges::find_if(pictures, [&](const FileEntry &one) {
            // The size first, which is already known. The number alone may be of a new file in the place of the old
            // one.
            if (one.size != mark.size || mark.file == 0 || result.marks.contains(one.path)) {
                return false;
            }
            const std::optional<Mark> now = markOf(one.path);
            return now && now->file == mark.file && now->time == mark.time;
        });
        if (found != pictures.end()) {
            result.marks.insert(found->path, {.file = mark.file, .size = mark.size, .time = mark.time});
            result.pictures.append(*found);
            continue;
        }
        if (!mark.gone.isValid()) {
            mark.gone = today;
        }
        if (mark.gone.daysTo(today) <= daysOfPatience) {
            result.marks.insert(key, mark);
        }
    }
    return result;
}

bool Favorites::store(const Marks &marks) const
{
    QJsonArray all;
    QStringList keys = marks.keys();
    keys.sort();
    for (const QString &key : std::as_const(keys)) {
        const Mark mark = marks.value(key);
        QJsonObject one{{u"path"_s, key}};
        if (mark.file != 0) {
            one.insert(u"file"_s, QString::number(mark.file));
            one.insert(u"size"_s, mark.size);
            one.insert(u"time"_s, mark.time);
        }
        if (mark.gone.isValid()) {
            one.insert(u"gone"_s, mark.gone.toString(Qt::ISODate));
        }
        all.append(one);
    }
    if (!QDir().mkpath(QFileInfo(m_file).path())) {
        return false;
    }
    QSaveFile file(m_file);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    file.write(QJsonDocument(QJsonObject{{u"favorites"_s, all}}).toJson());
    return file.commit();
}
} // namespace Orla
