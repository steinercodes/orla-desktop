#pragma once

#include <KConfigGroup>
#include <KConfigWatcher>
#include <KSharedConfig>

#include <QString>
#include <QStringList>

#include <optional>

// How a group of preferences is read, checked and stored. Used by every group of orlarc.
namespace Orla
{
// For the safe mode: this program ignores the stored preferences and stores none. Call it before reading any.
void useDefaultPreferences();
[[nodiscard]] bool usesDefaultPreferences();

// Names and texts, as they go to the file.
using Entries = QList<std::pair<QString, QString>>;

struct Range {
    int least;
    int most;

    [[nodiscard]] bool contains(int value) const
    {
        return value >= least && value <= most;
    }
};

// Each one gives nothing for a text that is missing or damaged, so that the default takes its place.
// KConfig itself reads any text that is not "true" as false.
[[nodiscard]] std::optional<bool> parseBool(const QString &text);
[[nodiscard]] std::optional<int> parseInt(const QString &text, Range range);
[[nodiscard]] std::optional<QString> parseChoice(const QString &text, const QStringList &choices);

[[nodiscard]] QString boolText(bool value);

// "Values" has read(group), entries(), isValid() and ==.
template <typename Values>
class StoredValues
{
public:
    StoredValues(const KSharedConfig::Ptr &config, const QString &name)
        : m_config(config), m_name(name), m_values(Values::read(config->group(name)))
    {
    }

    [[nodiscard]] const Values &values() const
    {
        return m_values;
    }
    [[nodiscard]] const QString &name() const
    {
        return m_name;
    }

    // Writes what changed. False when the values are not valid or were not stored; reload() tells what is there now.
    [[nodiscard]] bool save(const Values &next)
    {
        if (next == m_values) {
            return true;
        }
        if (!next.isValid()) {
            return false;
        }
        KConfigGroup group = m_config->group(m_name);
        const Entries before = m_values.entries();
        const Entries entries = next.entries();
        for (qsizetype i = 0; i < entries.size(); ++i) {
            const auto &[name, text] = entries[i];
            if (text != before[i].second) {
                group.writeEntry(name, text, KConfigBase::Notify);
            }
        }
        // Writes a new file and puts it in the place of the old one. The safe mode has none: the change is only for
        // now.
        if (!m_config->name().isEmpty() && !m_config->syncNow()) {
            m_config->markAsClean();
            m_config->reparseConfiguration();
            return false;
        }
        // A value that an administrator made immutable is silently kept by KConfig.
        return Values::read(group) == next;
    }

    // True when something changed.
    [[nodiscard]] bool reload()
    {
        const Values stored = Values::read(m_config->group(m_name));
        if (stored == m_values) {
            return false;
        }
        m_values = stored;
        return true;
    }

private:
    KSharedConfig::Ptr m_config;
    QString m_name;
    Values m_values;
};
} // namespace Orla
