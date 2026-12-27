#include "track.h"

#include "file_texts.h"

#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QRegularExpression>

#include <taglib/fileref.h>
#include <taglib/tag.h>
#include <taglib/tdebuglistener.h>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qsizetype longestText = 300;

// Any program can write in a file what it wants.
QString line(const TagLib::String &text)
{
    return QString::fromStdWString(text.toWString()).simplified().left(longestText);
}

// It writes about each damaged file, and that is nothing for the journal.
class NoWords : public TagLib::DebugListener
{
public:
    NoWords()
    {
        TagLib::setDebugListener(this);
    }
    ~NoWords() override
    {
        TagLib::setDebugListener(nullptr);
    }
    Q_DISABLE_COPY_MOVE(NoWords)
    void printMessage(const TagLib::String & /*message*/) override {}
};

QString typeOfName(const QString &name)
{
    return QMimeDatabase().mimeTypeForFile(name, QMimeDatabase::MatchExtension).name();
}
} // namespace

const QStringList &trackTypes()
{
    // The ones that tests/media/tst_player.cpp plays.
    static const QStringList types{u"audio/mpeg"_s,     u"audio/ogg"_s,       u"audio/flac"_s,      u"audio/mp4"_s,
                                   u"audio/aac"_s,      u"audio/vnd.wave"_s,  u"audio/x-aiff"_s,    u"audio/x-ms-wma"_s,
                                   u"audio/matroska"_s, u"audio/x-wavpack"_s, u"video/mp4"_s,       u"video/matroska"_s,
                                   u"video/webm"_s,     u"video/ogg"_s,       u"video/quicktime"_s, u"video/mpeg"_s,
                                   u"video/mp2t"_s,     u"video/vnd.avi"_s,   u"video/x-ms-wmv"_s,  u"video/3gpp"_s,
                                   u"video/x-flv"_s};
    return types;
}

QStringList audioTypes()
{
    return trackTypes().filter(QRegularExpression(u"^audio/"_s));
}

bool isVideoName(const QString &name)
{
    return typeOfName(name).startsWith("video/"_L1);
}

bool isTrackName(const QString &name)
{
    return trackTypes().contains(typeOfName(name));
}

bool isTrack(const QString &path)
{
    if (!QFileInfo(path).isFile()) {
        return false;
    }
    const QMimeType content = QMimeDatabase().mimeTypeForFile(path, QMimeDatabase::MatchContent);
    // Such as "audio/x-opus+ogg", which is one of "audio/ogg".
    if (std::ranges::any_of(trackTypes(), [&content](const QString &type) { return content.inherits(type); })) {
        return true;
    }
    // What holds the sound may be all that its beginning tells, and some have nothing there that tells them.
    static const QStringList holders{u"application/ogg"_s, u"application/x-matroska"_s, u"application/vnd.ms-asf"_s,
                                     u"application/octet-stream"_s};
    return holders.contains(content.name()) && isTrackName(QFileInfo(path).fileName());
}

Track plainTrack(const FileEntry &file)
{
    return {.url = file.url,
            .title = file.name.first(FileTexts::lengthOfBase(file.name)),
            .video = isVideoName(file.name),
            .modified = file.modified,
            .size = file.size};
}

Track readTrack(const FileEntry &file)
{
    static const NoWords noWords;
    Track track = plainTrack(file);
    const TagLib::FileRef content(QFile::encodeName(file.path).constData(), true, TagLib::AudioProperties::Fast);
    if (content.isNull()) {
        return track;
    }
    if (const TagLib::Tag *tag = content.tag()) {
        if (const QString title = line(tag->title()); !title.isEmpty()) {
            track.title = title;
        }
        track.by = line(tag->artist());
    }
    if (const TagLib::AudioProperties *sound = content.audioProperties()) {
        track.length = std::max(0, sound->lengthInMilliseconds());
    }
    return track;
}
} // namespace Orla
