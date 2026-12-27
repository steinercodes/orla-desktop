#include "note_drafts.h"

#include "text_file.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr QFileDevice::Permissions onlyMine = QFileDevice::ReadOwner | QFileDevice::WriteOwner;
// The text, with every letter written in the longest way.
constexpr qint64 mostStored = 7 * mostText;
constexpr qint64 daysForDisc = 7;
} // namespace

NoteDrafts::NoteDrafts(QString folder) : m_folder(std::move(folder)) {}

QString NoteDrafts::defaultFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + u"/orla/notes"_s;
}

QString NoteDrafts::nameFor(const QString &path) const
{
    const QByteArray sum = QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex();
    return m_folder + u'/' + QString::fromLatin1(sum) + u".json"_s;
}

bool NoteDrafts::keep(const NoteDraft &draft) const
{
    if (!QDir().mkpath(m_folder)) {
        return false;
    }
    QFile::setPermissions(m_folder, onlyMine | QFileDevice::ExeOwner);
    QSaveFile file(nameFor(draft.path));
    const QByteArray bytes = QJsonDocument(QJsonObject{{u"path"_s, draft.path},
                                                       {u"when"_s, draft.when.toUTC().toString(Qt::ISODate)},
                                                       {u"text"_s, draft.text}})
                                 .toJson(QJsonDocument::Compact);
    return file.open(QIODevice::WriteOnly) && file.setPermissions(onlyMine) && file.write(bytes) == bytes.size() &&
           file.commit();
}

std::optional<NoteDraft> NoteDrafts::read(const QString &name)
{
    QFile file(name);
    if (file.size() > mostStored || !file.open(QIODevice::ReadOnly)) {
        return std::nullopt;
    }
    const QJsonObject stored = QJsonDocument::fromJson(file.readAll()).object();
    const QString path = stored["path"_L1].toString();
    if (!QDir::isAbsolutePath(path) || !stored["text"_L1].isString()) {
        return std::nullopt;
    }
    return NoteDraft{.path = path,
                     .text = stored["text"_L1].toString(),
                     .when = QDateTime::fromString(stored["when"_L1].toString(), Qt::ISODate).toLocalTime()};
}

std::optional<NoteDraft> NoteDrafts::find(const QString &path) const
{
    return read(nameFor(path)).and_then([&](const NoteDraft &draft) {
        return draft.path == path ? std::optional(draft) : std::nullopt;
    });
}

void NoteDrafts::drop(const QString &path) const
{
    QFile::remove(nameFor(path));
}

QList<NoteDraft> NoteDrafts::lost() const
{
    QList<NoteDraft> drafts;
    const QStringList names = QDir(m_folder).entryList({u"*.json"_s}, QDir::Files);
    for (const QString &name : names) {
        const auto draft = read(m_folder + u'/' + name);
        if (!draft || FileStamp::of(draft->path).exists()) {
            continue;
        }
        const bool isOld = !draft->when.isValid() || draft->when.daysTo(QDateTime::currentDateTime()) >= daysForDisc;
        if (isOld || QFileInfo(draft->path).dir().exists()) {
            drafts.append(*draft);
        }
    }
    return drafts;
}
} // namespace Orla
