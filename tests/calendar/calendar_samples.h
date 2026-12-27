#pragma once

#include "agenda.h"
#include "events.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QObject>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

// For the test of the window: another day for the calendar, and its file as it is on the disk.
class CalendarSamples : public QObject
{
    Q_OBJECT

public:
    explicit CalendarSamples(QQmlEngine *engine) : QObject(engine), m_engine(engine) {}

    Q_INVOKABLE void setNow(const QString &moment)
    {
        agenda()->setNow(QDateTime::fromString(moment, Qt::ISODate));
    }
    Q_INVOKABLE static QString stored()
    {
        QFile file(Orla::Events::usualFile());
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }
    // As another program does.
    Q_INVOKABLE static bool store(const QString &text)
    {
        const QString path = Orla::Events::usualFile();
        QFile file(path);
        return QDir().mkpath(QFileInfo(path).path()) && file.open(QIODevice::WriteOnly) &&
               file.write(text.toUtf8()) == text.toUtf8().size();
    }
    // Without a permission nothing can be stored in the folder.
    Q_INVOKABLE static bool allow(bool writing)
    {
        const auto others = writing ? QFile::WriteOwner : QFile::Permissions();
        return QFile::setPermissions(QFileInfo(Orla::Events::usualFile()).path(),
                                     QFile::ReadOwner | QFile::ExeOwner | others);
    }
    Q_INVOKABLE static QStringList files()
    {
        return QDir(QFileInfo(Orla::Events::usualFile()).path()).entryList(QDir::Files, QDir::Name);
    }

private:
    Orla::Agenda *agenda()
    {
        return m_engine->singletonInstance<Orla::Agenda *>("Orla.Calendar", "Agenda");
    }

    QQmlEngine *m_engine;
};
