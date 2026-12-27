#pragma once

#include "agenda_item.h"

#include <KDirWatch>

#include <QByteArray>
#include <QDate>
#include <QHash>
#include <QObject>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class EventFile;

// The events of the person, in a file that every program of Orla follows. Only the calendar changes it.
class Events : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(Orla::Events::Problem problem READ problem NOTIFY changed)

public:
    enum class Problem : quint8 {
        None,
        // Some of it was not understood. The next change puts a copy of it aside.
        Damaged,
        // It cannot be read, so nothing is stored either.
        Unreadable,
    };
    Q_ENUM(Problem)

    // Without a file there are never any events.
    explicit Events(QString file, QObject *parent = nullptr);
    static Events *create(QQmlEngine *engine, QJSEngine *);
    [[nodiscard]] static QString usualFile();

    [[nodiscard]] Problem problem() const
    {
        return m_problem;
    }
    // Those of the whole day first, and then by time.
    [[nodiscard]] QList<AgendaItem> of(const QString &day) const
    {
        return m_days.value(day);
    }
    [[nodiscard]] const QHash<QString, QList<AgendaItem>> &days() const
    {
        return m_days;
    }
    Q_INVOKABLE [[nodiscard]] Orla::AgendaItem named(const QString &id) const;

    // Each one is stored at once. They fail, and saveFailed() says so, when that is not possible. An event without a
    // title, or on a day that does not exist, is no event.
    Q_INVOKABLE bool add(const QString &title, const QString &day, const QString &time, const QString &color);
    Q_INVOKABLE bool change(const QString &id, const QString &title, const QString &day, const QString &time,
                            const QString &color);
    Q_INVOKABLE bool move(const QString &id, const QString &day);
    Q_INVOKABLE bool remove(const QString &id);
    // Takes the last change of this program back, and gives the day of what it was about. Empty when there is none.
    Q_INVOKABLE QString undo();

Q_SIGNALS:
    void changed();
    void saveFailed();

private:
    // How an event was before a change: empty when it did not exist.
    struct Step {
        QString id;
        QByteArray before;
    };

    void load();
    // "what" returns the id of the event that it changed, or nothing.
    QString store(const std::function<QString(EventFile &)> &what);
    void show(const EventFile &file, Problem problem);
    bool keep(const QString &id, const std::function<QString(EventFile &)> &what);

    QString m_file;
    Problem m_problem = Problem::None;
    QHash<QString, QList<AgendaItem>> m_days;
    QList<Step> m_steps;
    KDirWatch m_watch;
    QTimer m_soon;
};
} // namespace Orla
