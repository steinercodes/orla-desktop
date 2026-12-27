#pragma once

#include <QByteArray>
#include <QString>

#include <expected>

namespace Orla
{
// Enough to know that a file is still the one that was read, without reading it again.
struct FileStamp {
    quint64 device = 0;
    quint64 number = 0; // Of the file in its disc. It stays the same with another name.
    qint64 size = -1;
    qint64 modified = 0; // In nanoseconds.

    [[nodiscard]] bool exists() const
    {
        return size >= 0;
    }
    [[nodiscard]] bool isSameFile(const FileStamp &other) const
    {
        return exists() && other.exists() && device == other.device && number == other.number;
    }
    bool operator==(const FileStamp &) const = default;
    [[nodiscard]] static FileStamp of(const QString &path);
    [[nodiscard]] static FileStamp ofOpen(int file);
};

enum class TextProblem : quint8 {
    Missing,
    Forbidden,
    NotAFile, // A folder, a device, and so on.
    TooLarge,
    NotText,
    Unreadable, // The disc failed.
    Full,       // The disc has no room.
    Unwritable, // Any other reason not to write.
};

// A text file, with what it takes to write it back as it was.
struct TextFile {
    QString text{};          // With "\n" between its lines.
    bool hasMark = false;    // The bytes that some programs put before a text in UTF-8.
    bool hasReturns = false; // "\r\n" between its lines.
    // In another encoding, or with different ends of lines. Writing it would change more than what the person wrote.
    bool isForeign = false;
    bool isWritable = false;
    FileStamp stamp{};
};

// More than this makes the editor slow: spec 0029, R12.
constexpr qint64 mostText = qint64(1024) * 1024;

[[nodiscard]] std::expected<TextFile, TextProblem> textFromBytes(const QByteArray &bytes);
[[nodiscard]] QByteArray bytesOf(const TextFile &file);

// Without the signs of an editor, as the one that stands for a picture, and those that no text has. The file would not
// be taken for a text the next time.
[[nodiscard]] QString onlyText(QString text);

// Links are followed, and only common files are opened.
[[nodiscard]] std::expected<TextFile, TextProblem> readTextFile(const QString &path);
// All of it or nothing, also when the computer stops in the middle. A file that was there keeps its permissions and
// what other programs noted about it. Not more than readTextFile() takes. Returns what the file is now.
[[nodiscard]] std::expected<FileStamp, TextProblem> writeTextFile(const QString &path, const TextFile &file);
} // namespace Orla
