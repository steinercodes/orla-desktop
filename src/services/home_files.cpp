#include "home_files.h"

#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QMimeDatabase>
#include <QSet>

#include <dirent.h>
#include <fcntl.h>
#include <mntent.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <memory>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qint64 often = 200; // Milliseconds between two news.

struct Closer {
    void operator()(DIR *folder) const
    {
        closedir(folder);
    }
};

FileSizes::Kind kindOf(const QMimeDatabase &types, const QString &name)
{
    const QMimeType type = types.mimeTypeForFile(name, QMimeDatabase::MatchExtension);
    const QString family = type.name().section(u'/', 0, 0);
    if (family == "image"_L1) {
        return FileSizes::Images;
    }
    if (family == "audio"_L1) {
        return FileSizes::Music;
    }
    if (family == "video"_L1) {
        return FileSizes::Videos;
    }
    // The documents of offices are archives for their type, and texts for the person.
    static const QStringList texts{u"application/pdf"_s,          u"application/rtf"_s,
                                   u"application/msword"_s,       u"application/epub+zip"_s,
                                   u"application/vnd.ms-excel"_s, u"application/vnd.ms-powerpoint"_s};
    const bool isText = type.inherits(u"text/plain"_s) || family == "text"_L1 || texts.contains(type.name()) ||
                        type.name().startsWith("application/vnd.oasis.opendocument"_L1) ||
                        type.name().startsWith("application/vnd.openxmlformats-officedocument"_L1);
    return isText ? FileSizes::Texts : FileSizes::Others;
}
} // namespace

QHash<QByteArray, QByteArray> mountedFolders()
{
    QHash<QByteArray, QByteArray> result;
    const auto close = [](FILE *list) { endmntent(list); };
    const std::unique_ptr<FILE, decltype(close)> list(setmntent("/proc/self/mounts", "re"), close);
    std::array<char, 16384> texts{};
    mntent one{};
    while (list && getmntent_r(list.get(), &one, texts.data(), static_cast<int>(texts.size())) != nullptr) {
        result.insert(one.mnt_dir, one.mnt_fsname);
    }
    return result;
}

FileSizes measureFiles(const QString &folder, const std::stop_token &stop,
                       const std::function<void(const FileSizes &)> &progress, bool withHidden)
{
    FileSizes sizes;
    struct stat top{};
    const QByteArray start = QFile::encodeName(folder);
    if (stat(start.constData(), &top) != 0) {
        return sizes;
    }
    // Their names have no links in them.
    const QHash<QByteArray, QByteArray> others = mountedFolders();
    const QByteArray real = QFile::encodeName(QFileInfo(folder).canonicalFilePath());
    const auto isOther = [&](const QByteArray &path) { return others.contains(real + path.sliced(start.size())); };
    const QMimeDatabase types;
    QHash<QByteArray, FileSizes::Kind> known; // By the end of the name, because there are many files and few kinds.
    QSet<ino_t> repeated;                     // The same file with another name takes no more space.
    QElapsedTimer time;
    time.start();
    QByteArrayList waiting{start};
    while (!waiting.isEmpty() && !stop.stop_requested()) {
        const QByteArray place = waiting.takeLast();
        const std::unique_ptr<DIR, Closer> files(opendir(place.constData()));
        while (const dirent *entry = files && !stop.stop_requested() ? readdir(files.get()) : nullptr) {
            const QByteArray name(entry->d_name);
            struct stat info{};
            if (name == "." || name == ".." || (!withHidden && name.startsWith('.')) ||
                (entry->d_type == DT_DIR && isOther(place + '/' + name)) ||
                fstatat(dirfd(files.get()), name.constData(), &info, AT_SYMLINK_NOFOLLOW) != 0 ||
                info.st_dev != top.st_dev) {
                continue;
            }
            if (S_ISDIR(info.st_mode)) {
                ++sizes.count;
                waiting.append(place + '/' + name);
            } else if (S_ISREG(info.st_mode)) {
                ++sizes.count;
                if (info.st_nlink > 1) {
                    if (repeated.contains(info.st_ino)) {
                        continue;
                    }
                    repeated.insert(info.st_ino);
                }
                const qsizetype dot = name.lastIndexOf('.');
                const QByteArray end = dot > 0 ? name.sliced(dot).toLower() : QByteArray();
                auto kind = known.find(end);
                if (kind == known.end()) {
                    kind = known.insert(end, end.isEmpty() ? FileSizes::Others
                                                           : kindOf(types, QString::fromUtf8("a" + end)));
                }
                // Some files have places without anything, which take no space.
                const qint64 written = qint64{512} * info.st_blocks;
                sizes.bytes.at(*kind) += written > 0 ? std::min<qint64>(info.st_size, written) : info.st_size;
            }
        }
        if (progress && time.elapsed() >= often) {
            time.restart();
            progress(sizes);
        }
    }
    return sizes;
}
} // namespace Orla
