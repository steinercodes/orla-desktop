#pragma once

#include "file_entry.h"

#include <QDate>
#include <QHash>
#include <QString>

namespace Orla
{
// Which pictures the person marked. The files stay as they are: the marks are in a file of Orla. Each one also has
// what tells a file from the others, so that a picture with another name, or in another folder, keeps its mark.
class Favorites
{
public:
    static constexpr int most = 20000;

    struct Mark {
        quint64 file = 0; // Its number in the disc.
        qint64 size = 0;
        qint64 time = 0; // When it changed.
        // Since when nobody finds it, as a day. It may be in the trash, or in a disc that is not here.
        QDate gone{};

        bool operator==(const Mark &) const = default;
    };
    // By path, or by the name that a picture of Orla has here.
    using Marks = QHash<QString, Mark>;

    explicit Favorites(QString file);

    [[nodiscard]] static QString usualFile();
    // The name of a picture here: its path, or "orla:dunas-d" for one that comes with Orla.
    [[nodiscard]] static QString keyOf(const QUrl &picture);

    [[nodiscard]] const Marks &marks() const
    {
        return m_marks;
    }
    [[nodiscard]] bool contains(const QUrl &picture) const
    {
        return m_marks.contains(keyOf(picture));
    }
    // False when it could not be stored, and then nothing changed.
    [[nodiscard]] bool set(const QUrl &picture, bool favorite);
    // The same marks after following their files.
    void take(const Marks &marks);

    // Where the marked files are now, and the pictures that are marked. Those with another name or place are looked for
    // in "pictures". For any thread, because a disc may be slow.
    struct Followed {
        Marks marks;
        QList<FileEntry> pictures;
    };
    [[nodiscard]] static Followed follow(const Marks &marks, const QList<FileEntry> &pictures, QDate today);

private:
    [[nodiscard]] bool store(const Marks &marks) const;

    QString m_file;
    Marks m_marks;
};
} // namespace Orla
