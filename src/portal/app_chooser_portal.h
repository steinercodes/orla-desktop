#pragma once

#include "choices.h"
#include "consent_queue.h"

#include <QDBusAbstractAdaptor>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QHash>

namespace Orla
{
// Which application opens a link or a file, for one that may not open it on its own.
class AppChooserPortal : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.AppChooser")
    Q_PROPERTY(uint version READ version CONSTANT)

public:
    static constexpr qsizetype most = 100;

    // They have to live longer than the portal.
    AppChooserPortal(ConsentQueue &queue, const Choices &choices, QObject *parent);

    [[nodiscard]] uint version() const // NOLINT(readability-convert-member-functions-to-static)
    {
        return 2;
    }

public Q_SLOTS:
    void ChooseApplication(const QDBusObjectPath &handle, const QString &application, const QString &parentWindow,
                           const QStringList &choices, const QVariantMap &options, const QDBusMessage &message,
                           uint &response, QVariantMap &results);
    void UpdateChoices(const QDBusObjectPath &handle, const QStringList &choices);

private:
    struct Asked {
        ConsentQueue::Id id = 0;
        QString last{};
    };

    [[nodiscard]] QList<Choice> installed(const QStringList &ids, const QString &last) const;

    ConsentQueue &m_queue;
    const Choices &m_choices;
    QHash<QString, Asked> m_asked; // By the path of the request.
};
} // namespace Orla
