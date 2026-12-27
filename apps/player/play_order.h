#pragma once

#include <QList>
#include <QUrl>

#include <functional>

namespace Orla
{
// What comes after and before the one that is playing. It has no list of its own: the files of the person change while
// they play, and each call gets the ones of that moment.
class PlayOrder
{
public:
    // A number from 0 to "end", without "end".
    using Chance = std::function<qsizetype(qsizetype end)>;

    PlayOrder();
    explicit PlayOrder(Chance chance);

    [[nodiscard]] bool isShuffled() const
    {
        return m_isShuffled;
    }
    void setShuffled(bool shuffled);
    // This one plays now. Somebody chose it, or it is what next() and previous() returned.
    void play(const QUrl &file);
    // Forgets what played.
    void clear();

    // Empty when there is no other. "wraps" goes from the last one to the first one. In any order, every one plays once
    // before the first of them plays again.
    [[nodiscard]] QUrl next(const QList<QUrl> &all, bool wraps);
    [[nodiscard]] QUrl previous(const QList<QUrl> &all);

private:
    [[nodiscard]] QUrl current() const
    {
        return m_place >= 0 ? m_played[m_place] : QUrl();
    }
    [[nodiscard]] QUrl beside(const QList<QUrl> &all, int step, bool wraps) const;

    Chance m_chance;
    bool m_isShuffled = false;
    QList<QUrl> m_played;   // In the order in which they did, since all of them began again.
    qsizetype m_place = -1; // Of the one that plays. There are others after it when the person went back.
};
} // namespace Orla
