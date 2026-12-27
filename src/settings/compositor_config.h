#pragma once

#include <KSharedConfig>

#include <QStringList>

namespace Orla
{
// The few values that Orla changes in the files of KWin. In an installed session these are not in the place that Plasma
// uses, and only orla-start knows where (spec 0021). Anywhere else, they are where KWin looks for them.
KSharedConfig::Ptr openCompositorConfig(const QString &file);
// KConfig tells nobody when a file has a place of its own.
void tellCompositor(const QString &file, const QString &group, const QStringList &keys);
} // namespace Orla
