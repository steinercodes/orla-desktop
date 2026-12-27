#pragma once

#include "active_share.h"
#include "choices.h"
#include "consent_queue.h"
#include "requests.h"
#include "screen_stream.h"

#include <QDBusAbstractAdaptor>
#include <QDBusArgument>
#include <QHash>

#include <memory>

namespace Orla
{
struct StreamDescription {
    uint node = 0;
    QVariantMap properties{};
};
QDBusArgument &operator<<(QDBusArgument &argument, const StreamDescription &stream);
const QDBusArgument &operator>>(const QDBusArgument &argument, StreamDescription &stream);

// Shows one monitor or window to an application until either side ends it. The person is asked every time.
class ScreenCastPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.ScreenCast")
    Q_PROPERTY(uint version READ version CONSTANT)
    Q_PROPERTY(uint AvailableSourceTypes READ availableSourceTypes CONSTANT)
    Q_PROPERTY(uint AvailableCursorModes READ availableCursorModes CONSTANT)

public:
    // They have to live longer than the portal.
    ScreenCastPortal(ConsentQueue &queue, Choices &choices, ActiveShares &shares, QObject *parent);
    ~ScreenCastPortal() override;
    Q_DISABLE_COPY_MOVE(ScreenCastPortal)

    [[nodiscard]] uint version() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return 6;
    }
    [[nodiscard]] uint availableSourceTypes() const;
    [[nodiscard]] uint availableCursorModes() const; // NOLINT(readability-convert-member-functions-to-static)

public Q_SLOTS:
    void CreateSession(const QDBusObjectPath &handle, const QDBusObjectPath &sessionHandle, const QString &application,
                       const QVariantMap &options, uint &response, QVariantMap &results);
    void SelectSources(const QDBusObjectPath &handle, const QDBusObjectPath &sessionHandle, const QString &application,
                       const QVariantMap &options, uint &response, QVariantMap &results);
    void Start(const QDBusObjectPath &handle, const QDBusObjectPath &sessionHandle, const QString &application,
               const QString &parentWindow, const QVariantMap &options, const QDBusMessage &message, uint &response,
               QVariantMap &results);

private:
    struct Share {
        PortalSession *session = nullptr;
        ChoiceKinds kinds = ChoiceKind::Monitor;
        ScreenCaster::Cursor cursor = ScreenCaster::Cursor::Hidden;
        bool isStarted = false;
        std::shared_ptr<ScreenStream> stream{};
    };

    void openStream(const QString &path, const QString &name, const Choice &choice, PortalRequest *request);
    void forget(const QString &path);

    ConsentQueue &m_queue;
    Choices &m_choices;
    ActiveShares &m_active;
    ScreenCaster m_caster;
    QHash<QString, Share> m_shares;
};
} // namespace Orla
