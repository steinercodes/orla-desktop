#pragma once

#include <QString>

namespace Orla
{
inline constexpr int longestNoticeTitle = 200;
inline constexpr int longestNoticeBody = 2000;
inline constexpr int longestNoticeAction = 60;
inline constexpr int mostNoticeActions = 4;
inline constexpr int mostNotices = 60; // That are kept.

// Without what only a program may want, such as control characters, and not longer than this.
[[nodiscard]] QString cleanNotice(QString text, int longest);
// What a program wrote, as plain text. The few marks that the standard allows go away, even though Orla says that it
// takes none, because many programs send them anyway. Everything else stays as it was written.
[[nodiscard]] QString plainNotice(const QString &text, int longest);
// Its title, a name or a button, in a single line. The standard allows no marks in them, so nothing goes away.
[[nodiscard]] QString plainNoticeLine(const QString &text, int longest);
// What a program allows on the lock screen, as Notice::lock has it: any other text is as if it said nothing.
[[nodiscard]] QString noticeLock(const QString &text);
} // namespace Orla
