#pragma once

#include "stored_values.h"

#include <QObject>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// A program is known by its desktop entry, or by "name:NAME" when it has none.
struct NoticeChoices {
    bool quiet = false;
    QStringList muted{};
    QStringList known{}; // Those that sent something, the last new one at the end.

    [[nodiscard]] static NoticeChoices read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
    bool operator==(const NoticeChoices &) const = default;
};

// Which notices reach the person, in every program of Orla.
class NoticePreferences : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // "Do not disturb": they only go to the list.
    Q_PROPERTY(bool quiet READ isQuiet WRITE setQuiet NOTIFY changed)
    Q_PROPERTY(QStringList known READ known NOTIFY changed)
    Q_PROPERTY(QStringList muted READ muted NOTIFY changed)

public:
    explicit NoticePreferences(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static NoticePreferences *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isQuiet() const
    {
        return m_choices.values().quiet;
    }
    void setQuiet(bool quiet);
    [[nodiscard]] QStringList known() const
    {
        return m_choices.values().known;
    }
    [[nodiscard]] QStringList muted() const
    {
        return m_choices.values().muted;
    }

    Q_INVOKABLE [[nodiscard]] bool isMuted(const QString &sender) const
    {
        return muted().contains(sender);
    }
    Q_INVOKABLE void setMuted(const QString &sender, bool muted);
    // It sent something. Those that are new are stored together, a moment later.
    void meet(const QString &sender);

Q_SIGNALS:
    void changed();

private:
    void save(const NoticeChoices &next);
    void storeMet();

    StoredValues<NoticeChoices> m_choices;
    KConfigWatcher::Ptr m_watcher;
    QStringList m_met;
    QTimer m_pause;
};
} // namespace Orla
