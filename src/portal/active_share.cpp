#include "active_share.h"

namespace Orla
{
void ActiveShares::add(const ActiveShare &share)
{
    m_all.setItems(m_all.items() + QList{share});
    Q_EMIT changed();
    Q_EMIT added(share);
}

void ActiveShares::remove(const QString &id)
{
    QList<ActiveShare> next = m_all.items();
    if (next.removeIf([&id](const ActiveShare &share) { return share.id == id; }) > 0) {
        m_all.setItems(next);
        Q_EMIT changed();
        Q_EMIT removed(id);
    }
}
} // namespace Orla
