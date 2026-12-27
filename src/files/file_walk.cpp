#include "file_walk.h"

#include <QDirIterator>
#include <QQueue>

namespace Orla
{
void walkFiles(const QString &folder, int depth, bool withHidden, const std::stop_token &stop,
               const std::function<bool(const QFileInfo &)> &visit,
               const std::function<bool(const QFileInfo &)> &enters)
{
    QDir::Filters kinds = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System;
    if (withHidden) {
        kinds |= QDir::Hidden;
    }
    QQueue<std::pair<QString, int>> waiting;
    waiting.enqueue({folder, depth});
    while (!waiting.isEmpty() && !stop.stop_requested()) {
        const auto [place, left] = waiting.dequeue();
        QDirIterator files(place, kinds);
        while (files.hasNext() && !stop.stop_requested()) {
            const QFileInfo info = files.nextFileInfo();
            if (!visit(info)) {
                return;
            }
            if (left != 0 && info.isDir() && !info.isSymLink() && (!enters || enters(info))) {
                waiting.enqueue({info.filePath(), left - 1});
            }
        }
    }
}
} // namespace Orla
