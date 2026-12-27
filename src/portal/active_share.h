#pragma once

#include "item_model.h"

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Something that an application sees right now.
struct ActiveShare {
    Q_GADGET
    QML_VALUE_TYPE(activeShare)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString application MEMBER application)
    Q_PROPERTY(QString source MEMBER source)

public:
    QString id{};
    QString application{}; // Its name.
    QString source{};      // What it sees.

    bool operator==(const ActiveShare &) const = default;
};

class ActiveShares : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The program has one")
    Q_PROPERTY(QAbstractItemModel *all READ all CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY changed)

public:
    using QObject::QObject;

    [[nodiscard]] ItemModel<ActiveShare> *all()
    {
        return &m_all;
    }
    [[nodiscard]] int count() const
    {
        return m_all.rowCount();
    }

    void add(const ActiveShare &share);
    void remove(const QString &id);

    // It leaves the list only when the application really does not see it any more.
    Q_INVOKABLE void stop(const QString &id)
    {
        Q_EMIT stopRequested(id);
    }

Q_SIGNALS:
    void changed();
    void added(const Orla::ActiveShare &share);
    void removed(const QString &id);
    void stopRequested(const QString &id);

private:
    ItemModel<ActiveShare> m_all;
};
} // namespace Orla
