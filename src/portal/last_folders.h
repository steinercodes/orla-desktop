#pragma once

#include <KSharedConfig>

#include <QUrl>

namespace Orla
{
// Where each application opened or saved its last file. Only for those that have an id.
class LastFolders
{
public:
    static constexpr qsizetype most = 200;

    explicit LastFolders(KSharedConfig::Ptr config);

    // Empty when it is not known, or not there any more.
    [[nodiscard]] QUrl of(const QString &application) const;
    void remember(const QString &application, const QUrl &folder);

private:
    KSharedConfig::Ptr m_config;
};
} // namespace Orla
