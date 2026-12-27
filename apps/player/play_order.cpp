#include "play_order.h"

#include <QRandomGenerator>
#include <QSet>

#include <algorithm>
#include <utility>

namespace Orla
{
PlayOrder::PlayOrder() : PlayOrder([](qsizetype end) { return QRandomGenerator::global()->bounded(end); }) {}

PlayOrder::PlayOrder(Chance chance) : m_chance(std::move(chance)) {}

void PlayOrder::setShuffled(bool shuffled)
{
    m_isShuffled = shuffled;
    // It begins with the one that plays.
    const QUrl now = current();
    clear();
    play(now);
}

void PlayOrder::clear()
{
    m_played.clear();
    m_place = -1;
}

void PlayOrder::play(const QUrl &file)
{
    if (file.isEmpty() || file == current()) {
        return;
    }
    if (m_place + 1 < m_played.size() && m_played[m_place + 1] == file) {
        ++m_place;
        return;
    }
    if (m_place > 0 && m_played[m_place - 1] == file) {
        --m_place;
        return;
    }
    // The ones that the person went back from played too, but the one before this is the current one.
    std::rotate(m_played.begin(), m_played.begin() + (m_place + 1), m_played.end());
    m_played.removeAll(file);
    m_played.append(file);
    m_place = m_played.size() - 1;
}

QUrl PlayOrder::beside(const QList<QUrl> &all, int step, bool wraps) const
{
    const qsizetype count = all.size();
    const qsizetype here = all.indexOf(current());
    if (count == 0 || (count == 1 && here == 0)) {
        return {};
    }
    // The current one may have gone away.
    const qsizetype wanted = here < 0 ? (step > 0 ? 0 : count - 1) : here + step;
    if (wanted >= 0 && wanted < count) {
        return all[wanted];
    }
    return wraps ? all[(wanted + count) % count] : QUrl();
}

QUrl PlayOrder::next(const QList<QUrl> &all, bool wraps)
{
    if (!m_isShuffled) {
        return beside(all, 1, wraps);
    }
    for (qsizetype i = m_place + 1; i < m_played.size(); ++i) {
        if (all.contains(m_played[i])) {
            m_played.remove(m_place + 1, i - m_place - 1);
            return m_played[m_place + 1];
        }
    }
    const QSet<QUrl> played(m_played.cbegin(), m_played.cend());
    QList<QUrl> others;
    std::ranges::copy_if(all, std::back_inserter(others), [&played](const QUrl &one) { return !played.contains(one); });
    if (others.isEmpty()) {
        const QUrl now = current();
        others = all;
        others.removeAll(now);
        clear();
        play(now);
    }
    return others.isEmpty() ? QUrl() : others[m_chance(others.size())];
}

QUrl PlayOrder::previous(const QList<QUrl> &all)
{
    if (!m_isShuffled) {
        return beside(all, -1, true);
    }
    for (qsizetype i = m_place - 1; i >= 0; --i) {
        if (all.contains(m_played[i])) {
            m_played.remove(i + 1, m_place - i - 1);
            m_place = i + 1;
            return m_played[i];
        }
    }
    return {};
}
} // namespace Orla
