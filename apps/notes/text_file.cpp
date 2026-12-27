#include "text_file.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStringDecoder>

#include <algorithm>
#include <cerrno>
#include <optional>

#include <sys/stat.h>
#include <sys/xattr.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr QByteArrayView mark("\xEF\xBB\xBF");

FileStamp stampFrom(const struct stat &facts)
{
    constexpr qint64 second = 1'000'000'000;
    return {.device = facts.st_dev,
            .number = facts.st_ino,
            .size = facts.st_size,
            .modified = qint64{facts.st_mtim.tv_sec} * second + facts.st_mtim.tv_nsec};
}

std::optional<QString> decoded(QStringDecoder decoder, QByteArrayView bytes)
{
    if (!decoder.isValid()) {
        return std::nullopt;
    }
    QString text = decoder.decode(bytes);
    return decoder.hasError() ? std::nullopt : std::optional(text);
}

// What a text never has, and other files almost always do.
bool isBinary(QChar letter)
{
    constexpr QStringView good(u"\t\n\r\f\v\b\x1b");
    return letter < u' ' && !good.contains(letter);
}

bool looksBinary(const QString &text)
{
    return std::ranges::any_of(text, isBinary);
}

// The editor makes other things of these.
bool isLost(QChar letter)
{
    return letter == u'\r' || letter == QChar::ParagraphSeparator || letter == QChar::ObjectReplacementCharacter ||
           letter == QChar(0xfdd0) || letter == QChar(0xfdd1);
}

// The permissions of other people and what programs noted, as the labels of Dolphin. The file that takes the place of
// this one has none of them, and would even have those that its folder gives to new files.
bool takeAttributes(int from, int to)
{
    constexpr auto access = "system.posix_acl_access";
    struct stat facts{};
    if (fstat(from, &facts) == 0) {
        // Only of a group of the person. Without it, the group of the person takes its place.
        (void)!fchown(to, static_cast<uid_t>(-1), facts.st_gid);
    }
    if (fgetxattr(from, access, nullptr, 0) < 0) {
        (void)fremovexattr(to, access);
    }
    QByteArray names(std::max<ssize_t>(flistxattr(from, nullptr, 0), 0), '\0');
    names.resize(std::max<ssize_t>(flistxattr(from, names.data(), names.size()), 0));
    for (const QByteArray &name : names.split('\0')) {
        const bool isAccess = name == access;
        if (!isAccess && !name.startsWith("user.")) {
            continue;
        }
        QByteArray value(std::max<ssize_t>(fgetxattr(from, name.constData(), nullptr, 0), 0), '\0');
        const ssize_t size = fgetxattr(from, name.constData(), value.data(), value.size());
        if ((size < 0 || fsetxattr(to, name.constData(), value.constData(), size, 0) != 0) && isAccess) {
            return false;
        }
    }
    return true;
}

TextProblem writingProblem(QFileDevice::FileError error, int number)
{
    if (number == ENOSPC || number == EDQUOT || error == QFileDevice::ResourceError) {
        return TextProblem::Full;
    }
    if (number == EACCES || number == EPERM || number == EROFS || error == QFileDevice::PermissionsError) {
        return TextProblem::Forbidden;
    }
    return number == ENOENT ? TextProblem::Missing : TextProblem::Unwritable;
}
} // namespace

FileStamp FileStamp::of(const QString &path)
{
    struct stat facts{};
    return ::stat(QFile::encodeName(path).constData(), &facts) == 0 ? stampFrom(facts) : FileStamp();
}

FileStamp FileStamp::ofOpen(int file)
{
    struct stat facts{};
    return fstat(file, &facts) == 0 ? stampFrom(facts) : FileStamp();
}

std::expected<TextFile, TextProblem> textFromBytes(const QByteArray &bytes)
{
    TextFile file;
    const auto wide = QStringConverter::encodingForData(bytes);
    if (wide && *wide != QStringConverter::Utf8) {
        const auto text = decoded(QStringDecoder(*wide), bytes);
        if (!text || looksBinary(*text)) {
            return std::unexpected(TextProblem::NotText);
        }
        file.text = *text;
        file.isForeign = true;
    } else {
        file.hasMark = bytes.startsWith(mark);
        const QByteArrayView inside = QByteArrayView(bytes).sliced(file.hasMark ? mark.size() : 0);
        if (inside.contains('\0')) {
            return std::unexpected(TextProblem::NotText);
        }
        // One flag keeps a second mark, which would be a part of the text. The other one tells a letter that is cut at
        // the end.
        auto text = decoded(QStringDecoder(QStringConverter::Utf8, QStringConverter::Flag::ConvertInitialBom |
                                                                       QStringConverter::Flag::Stateless),
                            inside);
        if (!text) {
            file.isForeign = true;
            text = decoded(QStringDecoder("windows-1252"), inside)
                       .value_or(QStringDecoder(QStringConverter::Latin1).decode(inside));
            if (looksBinary(*text)) {
                return std::unexpected(TextProblem::NotText);
            }
        }
        file.text = *text;
    }
    // Those of most of its lines, when they are different.
    file.hasReturns = file.text.count("\r\n"_L1) * 2 > file.text.count(u'\n');
    file.text.replace("\r\n"_L1, "\n"_L1);
    if (std::ranges::any_of(file.text, isLost)) {
        file.isForeign = true;
        std::ranges::replace_if(file.text, isLost, u'\n');
    }
    file.isForeign = file.isForeign || bytesOf(file) != bytes;
    return file;
}

QByteArray bytesOf(const TextFile &file)
{
    QString text = file.text;
    if (file.hasReturns) {
        text.replace(u'\n', "\r\n"_L1);
    }
    const QByteArray bytes = text.toUtf8();
    return file.hasMark ? mark.toByteArray() + bytes : bytes;
}

QString onlyText(QString text)
{
    text.removeIf([](QChar letter) {
        return isBinary(letter) || letter == QChar::ObjectReplacementCharacter || letter == QChar(0xfdd0) ||
               letter == QChar(0xfdd1);
    });
    return text;
}

std::expected<TextFile, TextProblem> readTextFile(const QString &path)
{
    const QFileInfo info(path);
    if (!info.exists()) {
        return std::unexpected(TextProblem::Missing);
    }
    if (!info.isFile()) {
        return std::unexpected(TextProblem::NotAFile);
    }
    if (info.size() > mostText) {
        return std::unexpected(TextProblem::TooLarge);
    }
    const FileStamp stamp = FileStamp::of(path);
    QFile source(path);
    if (!source.open(QIODevice::ReadOnly)) {
        return std::unexpected(info.isReadable() ? TextProblem::Unreadable : TextProblem::Forbidden);
    }
    // It may have grown since then, and some files do not tell how large they are.
    const QByteArray bytes = source.read(mostText + 1);
    if (source.error() != QFileDevice::NoError) {
        return std::unexpected(TextProblem::Unreadable);
    }
    if (bytes.size() > mostText) {
        return std::unexpected(TextProblem::TooLarge);
    }
    return textFromBytes(bytes).transform([&](TextFile file) {
        file.stamp = stamp;
        file.isWritable = info.isWritable();
        return file;
    });
}

std::expected<FileStamp, TextProblem> writeTextFile(const QString &path, const TextFile &file)
{
    const QByteArray bytes = bytesOf(file);
    if (bytes.size() > mostText) {
        return std::unexpected(TextProblem::TooLarge);
    }
    QFile before(path);
    const bool isThere = before.open(QIODevice::ReadOnly);
    QSaveFile target(path);
    // A file that can be changed, in a folder that cannot.
    target.setDirectWriteFallback(true);
    errno = 0;
    if (!target.open(QIODevice::WriteOnly)) {
        return std::unexpected(writingProblem(target.error(), errno));
    }
    // Without another file, when the folder does not take one, nothing changes.
    if (isThere && !FileStamp::ofOpen(target.handle()).isSameFile(FileStamp::ofOpen(before.handle())) &&
        !takeAttributes(before.handle(), target.handle())) {
        const int number = errno;
        target.cancelWriting();
        return std::unexpected(writingProblem(QFileDevice::NoError, number));
    }
    if (target.write(bytes) != bytes.size() || !target.commit()) {
        return std::unexpected(writingProblem(target.error(), errno));
    }
    return FileStamp::of(path);
}
} // namespace Orla
