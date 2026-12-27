#pragma once

#include "file_entry.h"

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A folder that every person has, with the name and the symbol of the design.
struct Place {
    Q_GADGET
    QML_VALUE_TYPE(place)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString symbol MEMBER symbol)
    Q_PROPERTY(QUrl url MEMBER url)

public:
    // "home", "desktop", "documents", "downloads", "pictures", "videos", "music" or "trash".
    QString id{};
    QString name{};
    QString symbol{};
    QUrl url{};

    bool operator==(const Place &) const = default;
};

// O.PLACES of design/orla-core.js, where this person has them, and how a path is written.
class Places : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QList<Orla::Place> all READ all CONSTANT)
    Q_PROPERTY(QUrl home READ home CONSTANT)
    Q_PROPERTY(QUrl trash READ trash CONSTANT)

public:
    explicit Places(QObject *parent = nullptr);

    [[nodiscard]] QList<Place> all() const
    {
        return m_all;
    }
    [[nodiscard]] static QUrl home();
    [[nodiscard]] static QUrl trash();
    // The one with this name of the design, or an empty one.
    Q_INVOKABLE [[nodiscard]] QUrl folder(const QString &id) const;
    // The place that is this folder itself, or empty.
    Q_INVOKABLE [[nodiscard]] QString placeOf(const QUrl &folder) const;
    // Something of the trash, or the trash itself.
    Q_INVOKABLE [[nodiscard]] static bool isInTrash(const QUrl &url);
    // One of these folders does not move, and does not change its name.
    Q_INVOKABLE [[nodiscard]] bool isPlace(const QUrl &url) const;
    // The folder itself, for what tells about it. The trash too.
    Q_INVOKABLE [[nodiscard]] Orla::FileEntry entryOf(const QUrl &folder) const;

    // "Documentos", or what the folder is called.
    Q_INVOKABLE [[nodiscard]] QString nameOf(const QUrl &folder) const;
    // The folders from the first one to this one, as {name, url}. "drive" is where a disc is open, with its name.
    Q_INVOKABLE [[nodiscard]] QVariantList steps(const QUrl &folder, const QString &drive = {},
                                                 const QString &driveName = {}) const;
    Q_INVOKABLE [[nodiscard]] static QUrl parentOf(const QUrl &folder);
    // In QML, the same address can be two different texts. Nothing is the same as an empty one.
    Q_INVOKABLE [[nodiscard]] static bool same(const QUrl &one, const QUrl &other);
    // In the folder with this path, at any depth, or the folder itself.
    Q_INVOKABLE [[nodiscard]] static bool isInside(const QUrl &url, const QString &folder);
    // "~/Documentos/Viagem".
    Q_INVOKABLE [[nodiscard]] static QString path(const QUrl &folder);
    Q_INVOKABLE [[nodiscard]] static QString shortPath(const QString &path);
    Q_INVOKABLE [[nodiscard]] static QUrl urlOf(const QString &path);
    // Of a path that a person wrote, from this folder on. Empty when there is nothing there. The case and the accents
    // do not matter when only one name fits.
    Q_INVOKABLE [[nodiscard]] static QUrl find(const QString &path, const QUrl &from);

private:
    QList<Place> m_all;
};
} // namespace Orla
