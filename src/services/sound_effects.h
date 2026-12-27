#pragma once

#include <QByteArray>
#include <QStringList>

namespace Orla
{
// The short sounds of the desktop, made here as O.sfx() of design/orla-media.js does.
[[nodiscard]] QStringList soundEffects();
// Samples for SoundServer::play(). Nothing for a name that does not exist.
[[nodiscard]] QByteArray soundEffect(const QString &name, const QString &timbre);
// Between two of them.
[[nodiscard]] QByteArray soundPause();
} // namespace Orla
