#pragma once

#include <QByteArray>
#include <QString>

namespace Orla
{
// Qt plays with FFmpeg, and only takes these wishes from the environment of the program. This goes before the first
// QMediaPlayer: looking for every kind of help that a graphics card may give held the window for seconds, and nothing
// here may open an address of the internet. What the person already set stays.
void prepareDecoder();
// After it: FFmpeg writes the name and the title of each file in the journal.
void silenceDecoder();

// How the card that draws the screen helps with a video: "cuda" or "vaapi". "root" is "/", except in the tests.
[[nodiscard]] QByteArray decodingHelp(const QString &root);
} // namespace Orla
