#pragma once

#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
struct GalleryValues {
    static constexpr int smallest = 130;
    static constexpr int largest = 300;

    int size = 196; // The least width of a picture in the grid.

    bool operator==(const GalleryValues &) const = default;
    [[nodiscard]] static GalleryValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

class GalleryPreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int size READ size WRITE setSize NOTIFY changed)
    Q_PROPERTY(int smallest READ smallest CONSTANT)
    Q_PROPERTY(int largest READ largest CONSTANT)

public:
    explicit GalleryPreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static GalleryPreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] int size() const
    {
        return m_stored.values().size;
    }
    void setSize(int size);
    [[nodiscard]] static int smallest()
    {
        return GalleryValues::smallest;
    }
    [[nodiscard]] static int largest()
    {
        return GalleryValues::largest;
    }

Q_SIGNALS:
    void changed();

private:
    StoredValues<GalleryValues> m_stored;
};
} // namespace Orla
