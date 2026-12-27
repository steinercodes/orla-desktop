#pragma once

#include "shortcut_table.h"

#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

class KKeySequenceRecorder;
class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The keys of each action of Orla, and how a person changes them. The registry of the compositor is the only place that
// has them. A key that already does something is refused, with the name of what it does.
class ShortcutList : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(GlobalKeys)
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY updated)
    // Changes together with any key, for the bindings that ask for them.
    Q_PROPERTY(int revision READ revision NOTIFY updated)
    // The actions whose keys are not the original ones.
    Q_PROPERTY(QStringList customized READ customized NOTIFY updated)
    // The action that waits for its new keys, or empty.
    Q_PROPERTY(QString recording READ recording NOTIFY recordingChanged)
    // How the page calls each action, to tell which one already has a key.
    Q_PROPERTY(QVariantMap names MEMBER m_names)

public:
    explicit ShortcutList(std::unique_ptr<ShortcutRegistry> registry, const DigitRow &digits,
                          QObject *parent = nullptr);
    ~ShortcutList() override;
    static ShortcutList *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const;
    [[nodiscard]] int revision() const
    {
        return m_revision;
    }
    [[nodiscard]] QStringList customized() const;
    [[nodiscard]] QString recording() const
    {
        return m_recording;
    }

    // The parts of the key that menus show. "revision" only makes a binding ask again.
    Q_INVOKABLE [[nodiscard]] QStringList keys(const QString &action, int revision = 0) const;
    // Waits for a key, which then does nothing else, also when it is one of the session.
    Q_INVOKABLE void record(const QString &action, QQuickWindow *window);
    Q_INVOKABLE void cancel();
    // Gives this key to the action, in the place of the one that is shown. False when it was refused.
    bool choose(const QString &action, const QKeySequence &key);
    // All of them, as in the first session.
    Q_INVOKABLE bool restore();
    // The keys of the customized actions, as text, to have them again later.
    [[nodiscard]] QVariantMap ownKeys() const;
    // These, and the original ones for the other actions. Returns how many did not get theirs: a key can belong to
    // another program by now.
    int useKeys(const QVariantMap &keys);

Q_SIGNALS:
    void updated();
    void recordingChanged();
    void chosen();
    void refused(const QString &reason);

private:
    [[nodiscard]] const Shortcut *find(const QString &action) const;
    [[nodiscard]] bool isThere(const Shortcut &shortcut) const;
    [[nodiscard]] bool isFree(const QKeySequence &key) const;
    void setRecording(const QString &action);

    std::unique_ptr<ShortcutRegistry> m_registry;
    std::unique_ptr<KKeySequenceRecorder> m_recorder;
    QList<Shortcut> m_table;
    QVariantMap m_names;
    QString m_recording;
    int m_revision = 0;
};
} // namespace Orla
