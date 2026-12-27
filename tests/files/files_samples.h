#pragma once

#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMimeData>
#include <QObject>
#include <QUrl>
#include <QWindow>

// The home of the test, from outside of the application: what another program would find in it or do there.
class FilesSamples : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString home READ home CONSTANT)

public:
    explicit FilesSamples(QObject *parent) : QObject(parent)
    {
        if (!home().startsWith(QStringLiteral("/tmp/"))) {
            qFatal("This only runs in a home of its own");
        }
    }

    [[nodiscard]] static QString home()
    {
        return QDir::homePath();
    }
    Q_INVOKABLE [[nodiscard]] static QUrl url(const QString &name)
    {
        return QUrl::fromLocalFile(path(name));
    }
    Q_INVOKABLE static void write(const QString &name, const QString &text)
    {
        QDir().mkpath(QFileInfo(path(name)).path());
        QFile file(path(name));
        if (!file.open(QIODevice::WriteOnly) || file.write(text.toUtf8()) < 0) {
            qFatal("%s was not written", qPrintable(name));
        }
    }
    // It changed so many minutes ago.
    Q_INVOKABLE static void age(const QString &name, int minutes)
    {
        QFile file(path(name));
        if (!file.open(QIODevice::ReadWrite) ||
            !file.setFileTime(QDateTime::currentDateTime().addSecs(qint64(-60) * minutes),
                              QFileDevice::FileModificationTime)) {
            qFatal("%s did not get another time", qPrintable(name));
        }
    }
    // With letters of Windows 1252.
    Q_INVOKABLE static void writeOld(const QString &name, const QString &text)
    {
        QFile file(path(name));
        if (!file.open(QIODevice::WriteOnly) || file.write(text.toLatin1()) < 0) {
            qFatal("%s was not written", qPrintable(name));
        }
    }
    // Whether the person may change it, and what is in it when it is a folder.
    Q_INVOKABLE static void lock(const QString &name, bool isLocked)
    {
        const auto rest = QFile::ReadOwner | (QFileInfo(path(name)).isDir() ? QFile::ExeOwner : QFile::Permissions());
        QFile::setPermissions(path(name), isLocked ? rest : rest | QFile::WriteOwner);
    }
    Q_INVOKABLE [[nodiscard]] static QString read(const QString &name)
    {
        QFile file(path(name));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QStringLiteral("(missing)");
    }
    Q_INVOKABLE static void makeFolder(const QString &name)
    {
        QDir().mkpath(path(name));
    }
    Q_INVOKABLE static void link(const QString &name, const QString &to)
    {
        QFile::link(to, path(name));
    }
    Q_INVOKABLE static void close(const QString &name, bool isClosed)
    {
        QFile::setPermissions(path(name),
                              isClosed ? QFile::Permissions() : QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }
    Q_INVOKABLE [[nodiscard]] static bool has(const QString &name)
    {
        const QFileInfo info(path(name));
        return info.exists() || info.isSymLink();
    }
    // A file, or a folder with everything in it.
    Q_INVOKABLE static void remove(const QString &name)
    {
        const QFileInfo info(path(name));
        if (info.isDir() && !info.isSymLink()) {
            QDir(path(name)).removeRecursively();
        } else {
            QFile::remove(path(name));
        }
    }
    Q_INVOKABLE [[nodiscard]] static QStringList names(const QString &folder)
    {
        return QDir(path(folder)).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    }
    Q_INVOKABLE static void rename(const QString &name, const QString &next)
    {
        QDir().mkpath(QFileInfo(path(next)).path());
        if (!QFile::rename(path(name), path(next))) {
            qFatal("%s did not get another name", qPrintable(name));
        }
    }
    Q_INVOKABLE static void copy(const QString &name, const QString &next)
    {
        QDir().mkpath(QFileInfo(path(next)).path());
        if (!QFile::copy(path(name), path(next))) {
            qFatal("%s was not copied", qPrintable(name));
        }
    }
    // As a keyboard with any letter does.
    Q_INVOKABLE static void type(const QString &text)
    {
        for (const QChar letter : text) {
            const int key = letter.unicode() < 128 ? letter.toUpper().unicode() : 0;
            QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, letter);
            QCoreApplication::sendEvent(QGuiApplication::focusWindow(), &press);
            QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, letter);
            QCoreApplication::sendEvent(QGuiApplication::focusWindow(), &release);
        }
    }
    // The one that the home had at the beginning.
    Q_INVOKABLE static void trashAgain()
    {
        const QString trash = QString::fromLocal8Bit(qgetenv("XDG_DATA_HOME")) + QStringLiteral("/Trash/");
        const QString name = QStringLiteral("Rascunho antigo.txt");
        QFile file(trash + QStringLiteral("files/") + name);
        QFile info(trash + QStringLiteral("info/") + name + QStringLiteral(".trashinfo"));
        const QByteArray origin = QUrl::toPercentEncoding(path(QStringLiteral("Documentos/") + name), "/");
        if (!info.open(QIODevice::WriteOnly) ||
            info.write("[Trash Info]\nPath=" + origin + "\nDeletionDate=2026-12-20T10:00:00\n") < 0 ||
            !file.open(QIODevice::WriteOnly) || file.write("Um rascunho") < 0) {
            qFatal("The trash was not written");
        }
    }
    Q_INVOKABLE static void clearClipboard()
    {
        QGuiApplication::clipboard()->clear();
    }

private:
    static QString path(const QString &name)
    {
        return QDir::cleanPath(home() + u'/' + name);
    }
};
