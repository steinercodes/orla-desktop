#pragma once

#include <QString>
#include <QStringList>

namespace Orla
{
class AppCatalog;

// The applications that open together with a session of Orla. They are the usual files of "autostart", with a name of
// their own and only for this desktop, so that others do not open them, and Orla does not open the ones of others.
class Autostart
{
public:
    explicit Autostart(QString directory = defaultDirectory());

    // The ids of their desktop entries.
    [[nodiscard]] QStringList applications() const;
    [[nodiscard]] bool add(const AppCatalog &catalog, const QString &id) const;
    [[nodiscard]] bool remove(const QString &id) const;
    // Files of an older version, which systemd opened too.
    void repair() const;

    [[nodiscard]] static QString defaultDirectory();

private:
    [[nodiscard]] QString fileOf(const QString &id) const;

    QString m_directory;
};
} // namespace Orla
