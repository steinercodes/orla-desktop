#pragma once

#include "choices.h"
#include "file_choice.h"
#include "last_folders.h"

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QList>

#include <functional>

namespace Orla
{
// (us): a pattern for the name, or a type.
struct PortalFilterRule {
    uint kind = 0;
    QString text{};
};
// (sa(us))
struct PortalFilter {
    QString name{};
    QList<PortalFilterRule> rules{};
};
// (ss)
struct PortalPair {
    QString id{};
    QString text{};
};
// (ssa(ss)s)
struct PortalOption {
    QString id{};
    QString label{};
    QList<PortalPair> values{};
    QString value{};
};
QDBusArgument &operator<<(QDBusArgument &argument, const PortalFilterRule &rule);
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalFilterRule &rule);
QDBusArgument &operator<<(QDBusArgument &argument, const PortalFilter &filter);
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalFilter &filter);
QDBusArgument &operator<<(QDBusArgument &argument, const PortalPair &pair);
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalPair &pair);
QDBusArgument &operator<<(QDBusArgument &argument, const PortalOption &option);
const QDBusArgument &operator>>(const QDBusArgument &argument, PortalOption &option);

// The files that an application opens or saves, which the person chooses. It gets nothing else, and what it writes is
// neither trusted nor endless.
class FileChooserPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.FileChooser")

public:
    // Shows it over the window of the application, and owns it from then on. False when that does not work.
    using Opener = std::function<bool(FileChoice *choice, const QString &parentWindow)>;

    // An application that asks again and again could otherwise fill the screen.
    static constexpr qsizetype mostOfOne = 3;
    static constexpr qsizetype most = 12;

    // They have to live longer than the portal.
    FileChooserPortal(const Choices &choices, LastFolders &folders, Opener show, QObject *parent);

public Q_SLOTS:
    void OpenFile(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                  const QString &title, const QVariantMap &options, const QDBusMessage &message, uint &response,
                  QVariantMap &results);
    void SaveFile(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                  const QString &title, const QVariantMap &options, const QDBusMessage &message, uint &response,
                  QVariantMap &results);
    void SaveFiles(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                   const QString &title, const QVariantMap &options, const QDBusMessage &message, uint &response,
                   QVariantMap &results);

private:
    struct Asked {
        QDBusObjectPath handle;
        QString application;
        QString parentWindow;
        QDBusMessage message;
    };

    struct Open {
        QString application;
        FileChoice *choice = nullptr;
    };

    [[nodiscard]] bool isTooMuch(const QString &application) const;
    void ask(const Asked &asked, FileRequest request, const QVariantMap &options);

    const Choices &m_choices;
    LastFolders &m_folders;
    Opener m_show;
    QList<Open> m_open;
};
} // namespace Orla
