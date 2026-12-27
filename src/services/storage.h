#pragma once

#include "home_files.h"

#include <QList>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <thread>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// A disc that stays in the computer, as the person finds it in their folders.
struct StoragePlace {
    Q_GADGET
    QML_VALUE_TYPE(storagePlace)
    Q_PROPERTY(QString folder MEMBER folder)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(bool system MEMBER system)
    Q_PROPERTY(qint64 size MEMBER size)
    Q_PROPERTY(qint64 free MEMBER free)

public:
    QString folder{};
    QString name{};      // Its label, or empty.
    bool system = false; // The one where Orla and the files of the person are.
    qint64 size = 0;
    qint64 free = 0;

    bool operator==(const StoragePlace &) const = default;
};

// How much the files of the person take, by kind. It is only measured when somebody asks, away from the interface, and
// nothing of it is kept.
class Storage : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // In bytes. They grow while it measures.
    Q_PROPERTY(qint64 images READ images NOTIFY changed)
    Q_PROPERTY(qint64 texts READ texts NOTIFY changed)
    Q_PROPERTY(qint64 music READ music NOTIFY changed)
    Q_PROPERTY(qint64 videos READ videos NOTIFY changed)
    Q_PROPERTY(qint64 others READ others NOTIFY changed)
    Q_PROPERTY(qint64 bytes READ bytes NOTIFY changed)
    Q_PROPERTY(qint64 count READ count NOTIFY changed)
    Q_PROPERTY(bool measuring READ isMeasuring NOTIFY changed)
    Q_PROPERTY(QString folder READ folder CONSTANT)
    Q_PROPERTY(QList<Orla::StoragePlace> places READ places NOTIFY changed)

public:
    using FindPlaces = std::function<QList<StoragePlace>()>;

    explicit Storage(QString folder, FindPlaces findPlaces, QObject *parent = nullptr);
    static Storage *create(QQmlEngine *engine, QJSEngine *);
    // Those of this computer.
    [[nodiscard]] static QList<StoragePlace> fixedPlaces();

    [[nodiscard]] qint64 images() const
    {
        return m_sizes.bytes.at(FileSizes::Images);
    }
    [[nodiscard]] qint64 texts() const
    {
        return m_sizes.bytes.at(FileSizes::Texts);
    }
    [[nodiscard]] qint64 music() const
    {
        return m_sizes.bytes.at(FileSizes::Music);
    }
    [[nodiscard]] qint64 videos() const
    {
        return m_sizes.bytes.at(FileSizes::Videos);
    }
    [[nodiscard]] qint64 others() const
    {
        return m_sizes.bytes.at(FileSizes::Others);
    }
    [[nodiscard]] qint64 bytes() const;
    [[nodiscard]] qint64 count() const
    {
        return m_sizes.count;
    }
    [[nodiscard]] bool isMeasuring() const
    {
        return m_measuring;
    }
    [[nodiscard]] QString folder() const
    {
        return m_folder;
    }
    [[nodiscard]] const QList<StoragePlace> &places() const
    {
        return m_places;
    }

    // Only for the places, which takes a moment.
    Q_INVOKABLE void look();
    // The places and the files, from the beginning. What was known stays until there is something new.
    Q_INVOKABLE void measure();
    Q_INVOKABLE void stop();

    // As the prototype writes it: "2,4 MB".
    Q_INVOKABLE [[nodiscard]] static QString text(qint64 bytes);

Q_SIGNALS:
    void changed();

private:
    void take(int round, const FileSizes &sizes, bool complete);

    QString m_folder;
    FindPlaces m_findPlaces;
    FileSizes m_sizes;
    QList<StoragePlace> m_places;
    int m_round = 0; // What another one still sends does not count.
    bool m_measuring = false;
    std::jthread m_work; // The last one, so that it ends before the rest goes away.
};
} // namespace Orla
