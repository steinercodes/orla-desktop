#pragma once

#include "app_entry.h"
#include "item_model.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Applications for a list that keeps what is on the screen, and only touches what differs from before.
class EntryModel : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QList<Orla::AppEntry> entries READ entries WRITE setEntries NOTIFY entriesChanged REQUIRED)
    // Each has its "entry".
    Q_PROPERTY(QAbstractItemModel *rows READ rows CONSTANT)

public:
    using QObject::QObject;

    [[nodiscard]] const QList<AppEntry> &entries() const
    {
        return m_rows.items();
    }
    void setEntries(const QList<AppEntry> &entries)
    {
        if (entries != m_rows.items()) {
            m_rows.setItems(entries);
            Q_EMIT entriesChanged();
        }
    }
    [[nodiscard]] QAbstractItemModel *rows()
    {
        return &m_rows;
    }

Q_SIGNALS:
    void entriesChanged();

private:
    ItemModel<AppEntry> m_rows;
};
} // namespace Orla
