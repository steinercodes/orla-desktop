#pragma once

#include <QFileInfo>
#include <QString>

#include <functional>
#include <stop_token>

namespace Orla
{
// Goes through a folder and what is inside of it, the nearest things first, without following links to folders. It ends
// when it is asked to, or when the visitor returns false. "depth" is how many folders down it goes, or -1 for all.
// "enters" leaves some of them out.
void walkFiles(const QString &folder, int depth, bool withHidden, const std::stop_token &stop,
               const std::function<bool(const QFileInfo &)> &visit,
               const std::function<bool(const QFileInfo &)> &enters = {});
} // namespace Orla
