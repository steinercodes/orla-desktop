#pragma once

#include <QList>
#include <QObject>
#include <QStringList>
#include <QUrl>

#include <functional>

namespace Orla
{
// "Show in the folder" of the other programs, by the name that all of them use in the session bus. While the session is
// of Orla, it comes here and goes to the application that the person chose, in place of opening the one of another
// desktop that is installed.
class FolderShower : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.FileManager1")

public:
    struct Ways {
        std::function<void(const QList<QUrl> &folders, const QString &activationToken)> showFolders;
        std::function<void(const QList<QUrl> &files, bool withProperties, const QString &activationToken)> showFiles;
    };

    // Any program can write anything here.
    static constexpr qsizetype most = 200;
    static constexpr qsizetype longest = 12'288; // Bytes of a path, three letters for each.

    explicit FolderShower(Ways ways, QObject *parent = nullptr);
    ~FolderShower() override;
    Q_DISABLE_COPY_MOVE(FolderShower)

    // Those that are files of this computer, or of the trash.
    [[nodiscard]] static QList<QUrl> known(const QStringList &addresses);

public Q_SLOTS:
    void ShowFolders(const QStringList &addresses, const QString &activationToken);
    void ShowItems(const QStringList &addresses, const QString &activationToken);
    void ShowItemProperties(const QStringList &addresses, const QString &activationToken);

private:
    Ways m_ways;
};
} // namespace Orla
