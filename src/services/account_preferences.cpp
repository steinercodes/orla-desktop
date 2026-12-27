#include "account_preferences.h"

#include "appearance_settings.h"

#include <QQmlEngine>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// Who draws them knows which ones exist, and draws the letter for any other.
bool isName(const QString &text)
{
    static const QRegularExpression name(uR"(^[A-Za-z][A-Za-z0-9-]{0,31}$)"_s);
    return name.match(text).hasMatch();
}
} // namespace

AccountValues AccountValues::read(const KConfigGroup &group)
{
    AccountValues result;
    const QString face = group.readEntry("Face", QString());
    const QString color = group.readEntry("Color", QString());
    if (isName(face)) {
        result.face = face;
    }
    if (isName(color)) {
        result.color = color;
    }
    return result;
}

Entries AccountValues::entries() const
{
    return {{u"Face"_s, face}, {u"Color"_s, color}};
}

bool AccountValues::isValid() const
{
    return (face.isEmpty() || isName(face)) && isName(color);
}

AccountPreferences::AccountPreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Account"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            Q_EMIT changed();
        }
    });
}

AccountPreferences *AccountPreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new AccountPreferences(AppearanceSettings::openConfig(), engine);
}

void AccountPreferences::setFace(const QString &face)
{
    AccountValues next = m_stored.values();
    next.face = face;
    store(next);
}

void AccountPreferences::setColor(const QString &color)
{
    AccountValues next = m_stored.values();
    next.color = color;
    store(next);
}

void AccountPreferences::store(const AccountValues &next)
{
    const bool stored = m_stored.save(next);
    const bool different = m_stored.reload();
    // Also when it was refused, so that a control goes back to what there is.
    if (different || !stored) {
        Q_EMIT changed();
    }
}
} // namespace Orla
