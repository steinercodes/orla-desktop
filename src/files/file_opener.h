#pragma once

#include "file_entry.h"
#include "launch_command.h"

#include <QObject>
#include <QQuickWindow>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// An application that can open a file.
struct FileApplication {
    Q_GADGET
    QML_VALUE_TYPE(fileApplication)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString icon MEMBER icon)
    Q_PROPERTY(bool ownIcon MEMBER ownIcon)

public:
    QString id{};
    QString name{};
    QString icon{};
    bool ownIcon = false; // "icon" is one of Orla.

    bool operator==(const FileApplication &) const = default;
};

// Opens files with the application of their type. A file is never executed by being opened: one that is written as a
// text is opened as a text, whatever the application of its type does, and for the other programs the person chooses.
class FileOpener : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    // Not for folders. chooseFor() comes when only the person can tell with what.
    Q_INVOKABLE void open(const QList<Orla::FileEntry> &files, QQuickWindow *from);
    // "always" also makes it the default one of the type of the first file.
    Q_INVOKABLE void openWith(const QList<Orla::FileEntry> &files, const QString &application, bool always,
                              QQuickWindow *from);
    // Those that say that they open this type, the default one first.
    Q_INVOKABLE [[nodiscard]] QList<Orla::FileApplication> applicationsFor(const Orla::FileEntry &file) const;
    // All the others that have a window and take files.
    Q_INVOKABLE [[nodiscard]] QList<Orla::FileApplication> otherApplications(const Orla::FileEntry &file) const;

    // The type, also by what is in the file.
    [[nodiscard]] static QString typeOf(const FileEntry &file);
    // Something that would run.
    [[nodiscard]] static bool isProgram(const QString &type);

Q_SIGNALS:
    void chooseFor(const QList<Orla::FileEntry> &files);
    void failed(const QString &reason);

protected:
    // For the tests.
    virtual std::optional<LaunchProblem> launch(const QString &application, const QList<QUrl> &files,
                                                const QString &activationToken);

private:
    void start(const QString &application, const QList<QUrl> &files, QQuickWindow *from);
};
} // namespace Orla
