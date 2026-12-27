#include "gallery_preferences.h"

#include "appearance_settings.h"

#include <QQmlEngine>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
GalleryValues GalleryValues::read(const KConfigGroup &group)
{
    const GalleryValues defaults;
    return {.size = parseInt(group.readEntry("Size", QString()), {smallest, largest}).value_or(defaults.size)};
}

Entries GalleryValues::entries() const
{
    return {{u"Size"_s, QString::number(size)}};
}

bool GalleryValues::isValid() const
{
    return size >= smallest && size <= largest;
}

GalleryPreferences::GalleryPreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Gallery"_s)
{
}

GalleryPreferences *GalleryPreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new GalleryPreferences(AppearanceSettings::openConfig(), engine);
}

void GalleryPreferences::setSize(int size)
{
    const GalleryValues next{.size = std::clamp(size, GalleryValues::smallest, GalleryValues::largest)};
    if (next == m_stored.values()) {
        return;
    }
    (void)m_stored.save(next); // The size of the pictures is not worth a message.
    (void)m_stored.reload();
    Q_EMIT changed();
}
} // namespace Orla
