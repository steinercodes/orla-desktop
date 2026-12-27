#pragma once

#include "stored_values.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// How the text of a document is shown.
struct NoteValues {
    static constexpr int smallest = 12;
    static constexpr int largest = 30;

    int size = 16;
    bool fixedWidth = false;
    bool wraps = true;

    bool operator==(const NoteValues &) const = default;
    [[nodiscard]] static NoteValues read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

class NotePreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int size READ size WRITE setSize NOTIFY changed)
    Q_PROPERTY(int smallest READ smallest CONSTANT)
    Q_PROPERTY(int largest READ largest CONSTANT)
    Q_PROPERTY(bool fixedWidth READ hasFixedWidth WRITE setFixedWidth NOTIFY changed)
    Q_PROPERTY(bool wraps READ wraps WRITE setWraps NOTIFY changed)

public:
    explicit NotePreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static NotePreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] int size() const
    {
        return m_stored.values().size;
    }
    // Between the smallest and the largest one.
    void setSize(int size);
    [[nodiscard]] static int smallest()
    {
        return NoteValues::smallest;
    }
    [[nodiscard]] static int largest()
    {
        return NoteValues::largest;
    }
    [[nodiscard]] bool hasFixedWidth() const
    {
        return m_stored.values().fixedWidth;
    }
    void setFixedWidth(bool has);
    [[nodiscard]] bool wraps() const
    {
        return m_stored.values().wraps;
    }
    void setWraps(bool wraps);

Q_SIGNALS:
    void changed();
    void saveFailed();

private:
    void store(const NoteValues &next);

    StoredValues<NoteValues> m_stored;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
