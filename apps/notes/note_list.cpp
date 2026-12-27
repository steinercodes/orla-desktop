#include "note_list.h"

#include "file_walk.h"
#include "places.h"
#include "text_file.h"
#include "text_search.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>

#include <algorithm>
#include <chrono>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
// Nobody has this many documents, but a folder may have anything.
constexpr int mostLookedAt = 20'000;
constexpr qsizetype mostWatched = 200;
constexpr qint64 beginning = 4096;
constexpr auto pause = 250ms;

NoteEntry entryOf(const QFileInfo &info)
{
    const QString path = info.absoluteFilePath();
    const QString name = info.fileName();
    return {.id = path,
            .url = QUrl::fromLocalFile(path),
            .name = name,
            .title = name.endsWith(".txt"_L1, Qt::CaseInsensitive) ? name.chopped(4) : name,
            .modified = info.lastModified(),
            .size = info.size()};
}

QString beginningOf(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray bytes = file.read(beginning);
    // The last line may be cut in the middle of a letter.
    return QString::fromUtf8(bytes);
}

bool has(const NoteEntry &note, const QString &wanted)
{
    if (FoldedText(note.name).contains(wanted)) {
        return true;
    }
    const auto file = readTextFile(note.id);
    return file && FoldedText(file->text).contains(wanted);
}

struct Found {
    QList<NoteEntry> notes;
    QStringList folders;
};

Found findNotes(const QStringList &places, const QUrl &current, const QString &wanted,
                const QHash<QString, NoteEntry> &known, const std::stop_token &stop)
{
    Found found{.notes = {}, .folders = places};
    int left = mostLookedAt;
    const auto take = [&found](const QFileInfo &info) {
        const QString path = info.absoluteFilePath();
        if (!std::ranges::contains(found.notes, path, &NoteEntry::id)) {
            found.notes.append(entryOf(info));
        }
    };
    const auto enters = [&found](const QFileInfo &folder) {
        const bool isOfPeople = !QFileInfo::exists(folder.filePath() + u"/.git"_s);
        if (isOfPeople) {
            found.folders.append(folder.filePath());
        }
        return isOfPeople;
    };
    for (const QString &place : places) {
        walkFiles(
            place, NoteList::depth, false, stop,
            [&](const QFileInfo &info) {
                if (NoteList::isNote(info.fileName()) && info.isFile()) {
                    take(info);
                }
                return --left > 0;
            },
            enters);
    }
    // Whatever its name is.
    const QFileInfo open(current.toLocalFile());
    if (current.isLocalFile() && open.isFile()) {
        take(open);
    }
    std::ranges::stable_sort(found.notes, std::greater(), &NoteEntry::modified);
    QList<NoteEntry> chosen;
    for (NoteEntry &note : found.notes) {
        if (stop.stop_requested() || chosen.size() >= NoteList::most) {
            break;
        }
        if (!wanted.isEmpty() && !has(note, wanted)) {
            continue;
        }
        const NoteEntry before = known.value(note.id);
        const bool isSame = before.modified == note.modified && before.size == note.size;
        note.detail = isSame ? before.detail : NoteList::detailOf(note.title, beginningOf(note.id));
        chosen.append(note);
    }
    found.notes = std::move(chosen);
    return found;
}
} // namespace

NoteList::NoteList(QObject *parent) : QObject(parent)
{
    m_soon.setSingleShot(true);
    connect(&m_soon, &QTimer::timeout, this, &NoteList::look);
    const auto lookSoon = [this] { m_soon.start(pause); };
    connect(&m_watch, &KDirWatch::dirty, this, lookSoon);
    connect(&m_watch, &KDirWatch::created, this, lookSoon);
    connect(&m_watch, &KDirWatch::deleted, this, lookSoon);
    m_soon.start(0ms);
}

NoteList::~NoteList() = default;

bool NoteList::isNote(const QString &name)
{
    return name.endsWith(".txt"_L1, Qt::CaseInsensitive) || name.endsWith(".md"_L1, Qt::CaseInsensitive);
}

QString NoteList::detailOf(const QString &title, const QString &beginning)
{
    QStringList lines;
    for (const QStringView line : QStringView(beginning).tokenize(u'\n')) {
        QStringView words = line.trimmed();
        // A title of Markdown.
        if (title.endsWith(".md"_L1, Qt::CaseInsensitive)) {
            while (words.startsWith(u'#')) {
                words = words.sliced(1);
            }
            words = words.trimmed();
        }
        if (!words.isEmpty()) {
            lines.append(words.toString());
        }
        if (lines.size() == 2) {
            break;
        }
    }
    if (lines.isEmpty()) {
        return {};
    }
    const QString name = title.endsWith(".md"_L1, Qt::CaseInsensitive) ? title.chopped(3) : title;
    return lines.size() > 1 && lines.constFirst().startsWith(name) ? lines.at(1) : lines.constFirst();
}

void NoteList::setWanted(const QString &wanted)
{
    if (wanted != m_wanted) {
        m_wanted = wanted;
        Q_EMIT wantedChanged();
        // While the person writes.
        m_soon.start(pause);
    }
}

void NoteList::setCurrent(const QUrl &current)
{
    if (current != m_current) {
        m_current = current;
        Q_EMIT currentChanged();
        if (rowOf(current) < 0) {
            m_soon.start(0ms);
        }
    }
}

void NoteList::look()
{
    m_soon.stop();
    QStringList places;
    const Places all;
    for (const auto &id : {u"documents"_s, u"desktop"_s}) {
        const QString path = all.folder(id).toLocalFile();
        // A computer without one of them has the home in its place.
        if (!path.isEmpty() && QDir(path) != QDir::home() && !places.contains(path)) {
            places.append(path);
        }
    }
    QHash<QString, NoteEntry> known;
    for (const NoteEntry &note : m_rows.items()) {
        known.insert(note.id, note);
    }
    m_work = std::jthread([this, round = ++m_round, places, current = m_current, wanted = m_wanted.trimmed(),
                           known](const std::stop_token &stop) {
        const Found found = findNotes(places, current, wanted, known, stop);
        if (stop.stop_requested()) {
            return;
        }
        QMetaObject::invokeMethod(
            this,
            [this, round, found] {
                if (round == m_round) {
                    m_rows.setItems(found.notes);
                    watch(found.folders);
                    m_isReady = true;
                    Q_EMIT listed();
                }
            },
            Qt::QueuedConnection);
    });
}

void NoteList::watch(const QStringList &folders)
{
    const QStringList next = folders.first(std::min(folders.size(), mostWatched));
    for (const QString &folder : std::as_const(m_watched)) {
        if (!next.contains(folder)) {
            m_watch.removeDir(folder);
        }
    }
    for (const QString &folder : next) {
        if (!m_watched.contains(folder)) {
            m_watch.addDir(folder);
        }
    }
    m_watched = next;
}

NoteEntry NoteList::entry(int row) const
{
    return m_rows.items().value(row);
}

int NoteList::rowOf(const QUrl &file) const
{
    const auto &all = m_rows.items();
    const auto found = std::ranges::find(all, file, &NoteEntry::url);
    return found == all.cend() ? -1 : static_cast<int>(std::distance(all.cbegin(), found));
}
} // namespace Orla
