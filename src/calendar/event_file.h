#pragma once

#include "agenda_item.h"

#include <QByteArray>
#include <QList>

#include <memory>
#include <optional>

struct icalcomponent_impl;

namespace Orla
{
// The events as they are in an iCalendar file (RFC 5545). What another program wrote there and Orla does not show, such
// as events that repeat, stays as it is.
class EventFile
{
public:
    // What is shown of a title. The form of an event has the same limit, so that one of another program stays whole.
    static constexpr qsizetype longestTitle = 500;

    // Of the text of a file. An empty one is a new calendar.
    explicit EventFile(const QByteArray &text = {});
    ~EventFile();
    EventFile(EventFile &&) noexcept;
    EventFile &operator=(EventFile &&) noexcept;

    // Some of the text was not understood, and is not in text() any more.
    [[nodiscard]] bool isDamaged() const
    {
        return m_damaged;
    }
    [[nodiscard]] QByteArray text() const;

    // In the time of this computer.
    [[nodiscard]] QList<AgendaItem> events() const;
    // One event as it is in the file, or nothing.
    [[nodiscard]] QByteArray event(const QString &id) const;

    // Returns the id of the new event. That of "item" is ignored.
    QString add(const AgendaItem &item);
    // Only what is not as before, so that a time of another program keeps its time zone.
    bool change(const AgendaItem &item);
    bool remove(const QString &id);
    // As event() gave it, in the place of the one with this id. Nothing takes it away.
    bool put(const QString &id, const QByteArray &event);

private:
    struct Release {
        void operator()(icalcomponent_impl *component) const;
    };
    [[nodiscard]] icalcomponent_impl *find(const QString &id) const;

    std::unique_ptr<icalcomponent_impl, Release> m_calendar;
    bool m_damaged = false;
};
} // namespace Orla
