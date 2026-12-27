#include "shortcuts.h"

#include "appearance_settings.h"
#include "kde_shortcut_registry.h"
#include "stored_values.h"

#include <KConfigGroup>
#include <KGlobalAccel>

#include <QAction>
#include <QLoggingCategory>

#include <algorithm>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcShell)

namespace Orla
{
namespace
{
constexpr QChar separator = u'\t'; // Between the name of an action and its keys.

// To know in the next session which keys they got.
QStringList written(const QList<Shortcut> &shortcuts)
{
    QStringList result;
    for (const Shortcut &shortcut : shortcuts) {
        result.append(QKeySequence::listToString(shortcut.keys, QKeySequence::PortableText));
    }
    return result;
}

} // namespace

Shortcuts::Shortcuts(std::unique_ptr<ShortcutRegistry> registry, KSharedConfig::Ptr config, const DigitRow &digits,
                     QObject *parent)
    : QObject(parent), m_registry(std::move(registry)), m_config(std::move(config)), m_table(shortcutTable(digits))
{
    connect(m_registry.get(), &ShortcutRegistry::changed, this, [this] { m_texts.clear(); });
}

Shortcuts *Shortcuts::create(QQmlEngine *engine, QJSEngine *)
{
    auto *shortcuts = new Shortcuts(std::make_unique<KdeShortcutRegistry>(), AppearanceSettings::openConfig(),
                                    currentDigitRow(), engine);
    if (shortcuts->m_registry->isAvailable()) {
        shortcuts->addAction(u"launch"_s, tr("Applications menu"));
        shortcuts->addAction(u"terminal"_s, tr("Open the terminal"));
        shortcuts->addAction(u"deskNew"_s, tr("New desktop"));
        shortcuts->addAction(u"settings"_s, tr("Settings"));
        shortcuts->addAction(u"overview"_s, tr("Overview"));
        shortcuts->addAction(u"files"_s, tr("Open the files"));
        shortcuts->addAction(u"volUp"_s, tr("Raise the volume"));
        shortcuts->addAction(u"volDown"_s, tr("Lower the volume"));
        shortcuts->addAction(u"mute"_s, tr("Mute"));
        shortcuts->addAction(u"mic"_s, tr("Turn the microphone on or off"));
        shortcuts->addAction(u"lightUp"_s, tr("Raise the brightness"));
        shortcuts->addAction(u"lightDown"_s, tr("Lower the brightness"));
        shortcuts->addAction(u"play"_s, tr("Play or pause"));
        shortcuts->addAction(u"pause"_s, tr("Pause what is playing"));
        shortcuts->addAction(u"stop"_s, tr("Stop what is playing"));
        shortcuts->addAction(u"next"_s, tr("Next song"));
        shortcuts->addAction(u"previous"_s, tr("Previous song"));
        shortcuts->addAction(u"cal"_s, tr("Calendar and notices"));
        shortcuts->addAction(u"power"_s, tr("Ask to turn off"));
    } else {
        qCWarning(lcShell) << "This compositor has no global shortcuts";
    }
    return shortcuts;
}

// With the keys of the last session, which may be none until they are assigned.
void Shortcuts::addAction(const QString &id, const QString &text)
{
    const Shortcut &shortcut = *std::ranges::find(m_table, id, &Shortcut::id);
    auto *action = new QAction(text, this);
    action->setObjectName(shortcut.action.name);
    connect(action, &QAction::triggered, this, [this, action, id] {
        Q_EMIT pressed(id, action->property("org.kde.kglobalaccel.activationToken").toString());
    });
    KGlobalAccel::setGlobalShortcut(action, shortcut.keys);
}

QString Shortcuts::text(const QString &id) const
{
    if (const auto known = m_texts.constFind(id); known != m_texts.cend()) {
        return *known;
    }
    const auto shortcut = std::ranges::find(m_table, id, &Shortcut::id);
    if (id.isEmpty() || shortcut == m_table.cend()) {
        return {};
    }
    const QString text = keyNames(shownKey(*shortcut, m_registry->keys(shortcut->action))).join(u' ');
    m_texts.insert(id, text);
    return text;
}

bool Shortcuts::assign()
{
    if (usesDefaultPreferences() || !m_registry->isAvailable()) {
        return true;
    }
    KConfigGroup group = m_config->group(u"Shortcuts"_s);
    const int known = group.readEntry("Version", 0);
    // The last ones of the table.
    const QList<Shortcut> digits = m_table.last(2 * std::tuple_size_v<DigitRow>);
    const QStringList before = group.readEntry("Digits", QStringList());
    QList<Shortcut> wanted;
    std::ranges::copy_if(m_table, std::back_inserter(wanted),
                         [known](const auto &one) { return !one.visits && one.since > known; });
    // Those that did not get their keys the last time, unless they have others since then.
    for (const QString &line : group.readEntry("Missing", QStringList())) {
        const QString name = line.section(separator, 0, 0);
        const QString text = line.section(separator, 1);
        const auto given =
            text.isEmpty() ? QList<QKeySequence>() : QKeySequence::listFromString(text, QKeySequence::PortableText);
        const auto one =
            std::ranges::find(m_table, name, [](const Shortcut &shortcut) { return shortcut.action.name; });
        if (one != m_table.cend() && one->since <= known && haveSameKeys(m_registry->keys(one->action), given)) {
            wanted.append(*one);
        }
    }
    if (known > 0 && before.size() == digits.size()) {
        for (qsizetype i = 0; i < digits.size(); ++i) {
            // Read as the registry reads its own file, where the text of a dead key becomes another key. So these are
            // given again in each session.
            const auto given = QKeySequence::listFromString(before[i], QKeySequence::PortableText);
            if (!haveSameKeys(digits[i].keys, given) && haveSameKeys(m_registry->keys(digits[i].action), given)) {
                wanted.append(digits[i]);
            }
        }
    }
    const QStringList missing = give(wanted);
    group.writeEntry("Version", shortcutsVersion);
    group.writeEntry("Digits", written(digits));
    missing.isEmpty() ? group.deleteEntry("Missing") : group.writeEntry("Missing", missing);
    // Nothing is written when nothing changed.
    return m_config->syncNow() && missing.isEmpty();
}

// Returns those that did not get them, with the keys that they have instead.
QStringList Shortcuts::give(const QList<Shortcut> &shortcuts)
{
    for (const Shortcut &shortcut : shortcuts) {
        m_registry->setKeys(shortcut.action, shortcut.keys);
    }
    QStringList names;
    QStringList missing;
    for (const Shortcut &shortcut : shortcuts) {
        if (const auto keys = m_registry->keys(shortcut.action); !haveSameKeys(keys, shortcut.keys)) {
            names.append(shortcut.action.name);
            missing.append(shortcut.action.name + separator +
                           QKeySequence::listToString(keys, QKeySequence::PortableText));
        }
    }
    if (!names.isEmpty()) {
        qCWarning(lcShell) << "These shortcuts did not get their keys:" << names;
    }
    return missing;
}
} // namespace Orla
