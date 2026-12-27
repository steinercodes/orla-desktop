#pragma once

#include <QList>
#include <QString>

#include <optional>

namespace orla::proof {

struct DesktopEntry {
    QString id; // For example "firefox.desktop".
    QString name;
    QString startupWmClass;
};

// Maps a window's app_id to an installed desktop entry. Window titles are never used.
class AppIdentity
{
public:
    explicit AppIdentity(QList<DesktopEntry> entries);

    // No value when nothing matches or when the match would be ambiguous.
    [[nodiscard]] std::optional<DesktopEntry> resolve(const QString &appId) const;

private:
    QList<DesktopEntry> m_entries;
};

} // namespace orla::proof
