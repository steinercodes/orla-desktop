#pragma once

#include <QByteArray>
#include <QHash>
#include <QString>

#include <array>
#include <functional>
#include <stop_token>

namespace Orla
{
// What takes the space of a folder, by kind of file.
struct FileSizes {
    enum Kind : quint8 { Images, Texts, Music, Videos, Others };
    static constexpr int kinds = 5;

    std::array<qint64, kinds> bytes{};
    qint64 count = 0; // Files and folders.

    bool operator==(const FileSizes &) const = default;
};

// The folders where something else opens, with what opens in each of them. It does not ask any of them: one of another
// computer that is gone would never answer.
[[nodiscard]] QHash<QByteArray, QByteArray> mountedFolders();

// Goes through all of the folder, except for links and for other discs that open inside of it. It tells what it has
// from time to time, and stops when it is asked to. It only reads names and sizes.
[[nodiscard]] FileSizes measureFiles(const QString &folder, const std::stop_token &stop,
                                     const std::function<void(const FileSizes &)> &progress = {},
                                     bool withHidden = false);
} // namespace Orla
