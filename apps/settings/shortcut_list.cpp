#include "shortcut_list.h"

#include "kde_shortcut_registry.h"

#include <KKeySequenceRecorder>

#include <QQmlEngine>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
ShortcutList::ShortcutList(std::unique_ptr<ShortcutRegistry> registry, const DigitRow &digits, QObject *parent)
    : QObject(parent), m_registry(std::move(registry)), m_recorder(std::make_unique<KKeySequenceRecorder>(nullptr)),
      m_table(shortcutTable(digits))
{
    // Also a key alone, to explain why it cannot be one.
    m_recorder->setPatterns(KKeySequenceRecorder::ModifierAndKey | KKeySequenceRecorder::Key);
    m_recorder->setMultiKeyShortcutsAllowed(false);
    connect(m_recorder.get(), &KKeySequenceRecorder::gotKeySequence, this, [this](const QKeySequence &key) {
        const QString action = m_recording;
        if (action.isEmpty()) {
            return;
        }
        if (key.isEmpty() || key == QKeySequence(Qt::Key_Escape)) {
            cancel();
        } else if (choose(action, key)) {
            cancel();
            Q_EMIT chosen();
        } else {
            // It goes on waiting, as in the prototype.
            QMetaObject::invokeMethod(
                this,
                [this, action] {
                    if (m_recording == action) {
                        m_recorder->startRecording();
                    }
                },
                Qt::QueuedConnection);
        }
    });
    connect(m_registry.get(), &ShortcutRegistry::changed, this, [this] {
        ++m_revision;
        Q_EMIT updated();
    });
}

ShortcutList::~ShortcutList() = default;

ShortcutList *ShortcutList::create(QQmlEngine *engine, QJSEngine *)
{
    return new ShortcutList(std::make_unique<KdeShortcutRegistry>(), currentDigitRow(), engine);
}

bool ShortcutList::isAvailable() const
{
    return m_registry->isAvailable();
}

const Shortcut *ShortcutList::find(const QString &action) const
{
    const auto found = std::ranges::find(m_table, action, &Shortcut::id);
    return action.isEmpty() || found == m_table.cend() ? nullptr : &*found;
}

bool ShortcutList::isThere(const Shortcut &shortcut) const
{
    return !shortcut.visits || m_registry->has(shortcut.action);
}

QStringList ShortcutList::customized() const
{
    if (!isAvailable()) {
        return {};
    }
    QList<Shortcut> there;
    std::ranges::copy_if(m_table, std::back_inserter(there),
                         [this](const Shortcut &shortcut) { return !shortcut.id.isEmpty() && isThere(shortcut); });
    QList<ShortcutAction> actions;
    std::ranges::transform(there, std::back_inserter(actions), &Shortcut::action);
    const QList<QList<QKeySequence>> keys = m_registry->keysOfAll(actions);
    QStringList result;
    for (qsizetype i = 0; i < there.size(); ++i) {
        if (!haveSameKeys(keys[i], there[i].keys)) {
            result.append(there[i].id);
        }
    }
    return result;
}

QStringList ShortcutList::keys(const QString &action, int) const
{
    const Shortcut *shortcut = find(action);
    return shortcut ? keyNames(shownKey(*shortcut, m_registry->keys(shortcut->action))) : QStringList();
}

void ShortcutList::record(const QString &action, QQuickWindow *window)
{
    if (!find(action) || !window || !isAvailable()) {
        return;
    }
    cancel();
    m_recorder->setWindow(window);
    m_recorder->startRecording();
    setRecording(action);
}

void ShortcutList::cancel()
{
    setRecording({});
    m_recorder->cancelRecording();
}

bool ShortcutList::choose(const QString &action, const QKeySequence &key)
{
    const Shortcut *shortcut = find(action);
    if (!shortcut) {
        return false;
    }
    if (!isForSession(key)) {
        Q_EMIT refused(tr("Use Meta or Alt together with another key"));
        return false;
    }
    QList<QKeySequence> keys = m_registry->keys(shortcut->action);
    const QKeySequence shown = shownKey(*shortcut, keys);
    if (key == shown) {
        return true;
    }
    const ShortcutOwner owner = m_registry->owner(key);
    if (!owner.action.name.isEmpty() && owner.action != shortcut->action) {
        const auto known = std::ranges::find(m_table, owner.action, &Shortcut::action);
        const QString name = known == m_table.cend() ? QString() : m_names.value(known->id).toString();
        Q_EMIT refused(tr("Already used in “%1”").arg(name.isEmpty() ? owner.title : name));
        return false;
    }
    keys.removeAll(shown);
    keys.removeAll(key);
    keys.prepend(key);
    m_registry->setKeys(shortcut->action, keys);
    if (!haveSameKeys(m_registry->keys(shortcut->action), keys)) {
        Q_EMIT refused(tr("The compositor did not accept this shortcut"));
        return false;
    }
    return true;
}

bool ShortcutList::restore()
{
    cancel();
    QList<Shortcut> there;
    std::ranges::copy_if(m_table, std::back_inserter(there),
                         [this](const Shortcut &shortcut) { return isThere(shortcut); });
    for (const Shortcut &shortcut : std::as_const(there)) {
        m_registry->setKeys(shortcut.action, shortcut.keys);
    }
    if (std::ranges::all_of(there, [this](const Shortcut &shortcut) {
            return haveSameKeys(m_registry->keys(shortcut.action), shortcut.keys);
        })) {
        return true;
    }
    Q_EMIT refused(tr("The compositor did not accept this shortcut"));
    return false;
}

QVariantMap ShortcutList::ownKeys() const
{
    QVariantMap result;
    const QStringList actions = customized();
    for (const QString &action : actions) {
        result.insert(action,
                      QKeySequence::listToString(m_registry->keys(find(action)->action), QKeySequence::PortableText));
    }
    return result;
}

int ShortcutList::useKeys(const QVariantMap &keys)
{
    restore();
    int refused = 0;
    QList<std::pair<const Shortcut *, QList<QKeySequence>>> wanted;
    for (auto given = keys.cbegin(); given != keys.cend(); ++given) {
        const Shortcut *shortcut = find(given.key());
        const auto sequences = QKeySequence::listFromString(given.value().toString(), QKeySequence::PortableText);
        const bool isGood = std::ranges::all_of(sequences, [shortcut](const QKeySequence &key) {
            return isForSession(key) || (shortcut && shortcut->keys.contains(key));
        });
        if (shortcut && isThere(*shortcut) && !sequences.isEmpty() && isGood) {
            wanted.append({shortcut, sequences});
        } else {
            ++refused;
        }
    }
    // Two of them may have changed places. So all of them let their keys go first.
    for (const auto &[shortcut, sequences] : std::as_const(wanted)) {
        m_registry->setKeys(shortcut->action, {});
    }
    QList<const Shortcut *> without;
    for (const auto &[shortcut, sequences] : std::as_const(wanted)) {
        QList<QKeySequence> free;
        std::ranges::copy_if(sequences, std::back_inserter(free), [this](const auto &key) { return isFree(key); });
        m_registry->setKeys(shortcut->action, free);
        if (!haveSameKeys(m_registry->keys(shortcut->action), sequences)) {
            ++refused;
        }
        if (free.isEmpty()) {
            without.append(shortcut);
        }
    }
    // The original one is better than none.
    for (const Shortcut *shortcut : std::as_const(without)) {
        QList<QKeySequence> free;
        std::ranges::copy_if(shortcut->keys, std::back_inserter(free), [this](const auto &key) { return isFree(key); });
        m_registry->setKeys(shortcut->action, free);
    }
    return refused;
}

bool ShortcutList::isFree(const QKeySequence &key) const
{
    return m_registry->owner(key).action.name.isEmpty();
}

void ShortcutList::setRecording(const QString &action)
{
    if (action != m_recording) {
        m_recording = action;
        Q_EMIT recordingChanged();
    }
}
} // namespace Orla
