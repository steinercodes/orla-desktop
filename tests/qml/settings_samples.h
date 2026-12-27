#pragma once

#include "file_types.h"
#include "other_shell.h"
#include "permission_store.h"

#include <KConfig>
#include <KConfigGroup>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QUrl>
#include <QWindow>

#include <algorithm>
#include <memory>

// What the settings find around them in their tests: a few invented applications, and a shell that comes and goes.
class SettingsSamples : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList asked READ asked)

public:
    explicit SettingsSamples(QObject *parent) : QObject(parent)
    {
        // Before anything reads them.
        for (const char *name : {"DATA_HOME", "CACHE_HOME", "DATA_DIRS", "CONFIG_DIRS"}) {
            qputenv(QByteArray("XDG_").append(name).constData(),
                    QFile::encodeName(m_directory.filePath(QString::fromLatin1(name))));
        }
        qputenv("XDG_CURRENT_DESKTOP", "Orla");
        // Its account only exists in this directory.
        const QString program = m_directory.filePath(QStringLiteral("passwd"));
        QFile known(m_directory.filePath(QStringLiteral("known")));
        if (!QFile::copy(QStringLiteral(ORLA_FAKE_PASSWD), program) || !known.open(QIODevice::WriteOnly) ||
            known.write("onda azul\n") < 0) {
            qFatal("No program for the password");
        }
        qputenv("ORLA_PASSWORD_PROGRAM", QFile::encodeName(program));
        if (!writeFileTypes(m_directory.filePath(QStringLiteral("DATA_HOME")), {{"inode/directory", {}},
                                                                                {"image/jpeg", "jpg"},
                                                                                {"text/plain", "txt"},
                                                                                {"application/pdf", "pdf"},
                                                                                {"audio/flac", "flac"}})) {
            qFatal("No types of files");
        }
        // The files that the storage counts, by name and size in KiB.
        const QString home = m_directory.filePath(QStringLiteral("home"));
        qputenv("HOME", QFile::encodeName(home));
        for (const auto &[name, size] : {std::pair("Fotos/praia.jpg", 1500), std::pair("Notas/lista.txt", 120),
                                         std::pair("Notas/contrato.pdf", 300), std::pair("Música/onda.flac", 700),
                                         std::pair("cópia.zip", 200), std::pair(".cache/escondido.jpg", 5000)}) {
            const QString path = home + QLatin1Char('/') + QString::fromUtf8(name);
            QDir().mkpath(QFileInfo(path).path());
            QFile file(path);
            if (file.open(QIODevice::WriteOnly)) {
                file.resize(qint64{size} * 1024);
            }
        }
        // As if these had already sent a notice: one of them has no desktop entry, and another one is gone.
        KConfig preferences(QStringLiteral("orlarc"), KConfig::SimpleConfig);
        preferences.group(QStringLiteral("Notices"))
            .writeEntry("Known", R"(["firefox.desktop","name:Backup","gone.desktop"])");
        preferences.syncNow();
        const QString entries = m_directory.filePath(QStringLiteral("DATA_HOME/applications"));
        QDir().mkpath(entries);
        // The browsers only write down what they were asked to open.
        const QString opener = m_directory.filePath(QStringLiteral("open"));
        QFile script(opener);
        if (!script.open(QIODevice::WriteOnly) ||
            script.write("#!/bin/sh\necho \"$@\" > \"$(dirname \"$0\")/home/.opened\"\n") < 0 ||
            !script.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)) {
            qFatal("No browser");
        }
        const char *browser = "MimeType=x-scheme-handler/http;";
        const char *terminal = "Categories=TerminalEmulator;";
        for (const auto &[id, name, more] :
             {std::tuple("firefox", "Firefox", browser), std::tuple("second", "Second browser", browser),
              std::tuple("Alacritty", "Alacritty", terminal), std::tuple("another", "Another terminal", terminal),
              std::tuple("long", "Application with a name that is longer than most of them",
                         "Comment=And a description that says a lot about everything that it can do for a person")}) {
            QFile file(entries + QLatin1Char('/') + QLatin1StringView(id) + QLatin1StringView(".desktop"));
            if (file.open(QIODevice::WriteOnly)) {
                file.write("[Desktop Entry]\nType=Application\nExec=" +
                           (more == browser ? QFile::encodeName(opener) + " %u" : QByteArray("/bin/true")) +
                           "\nName=" + name + '\n' + more + '\n');
            }
        }
    }

    Q_INVOKABLE void startShell(int desktops, bool arranges = true)
    {
        QJsonArray list;
        for (int i = 1; i <= desktops; ++i) {
            list.append(QJsonObject{{QStringLiteral("id"), QString::number(i)},
                                    {QStringLiteral("name"), QStringLiteral("Desktop %1").arg(i)},
                                    {QStringLiteral("windows"), i - 1},
                                    {QStringLiteral("current"), i == 1}});
        }
        const QJsonObject state{{QStringLiteral("desktops"), list}, {QStringLiteral("arranges"), arranges}};
        if (!m_shell) {
            m_shell = std::make_unique<OtherShell>();
        }
        m_shell->asked.clear();
        m_shell->state = QString::fromUtf8(QJsonDocument(state).toJson());
        Q_EMIT m_shell->StateChanged();
    }
    Q_INVOKABLE void stopShell()
    {
        m_shell.reset();
    }
    // Less than none for a session without them.
    Q_INVOKABLE void keepNotices(int count)
    {
        m_notices.reset();
        if (count >= 0) {
            m_notices = std::make_unique<OtherNotices>(count);
        }
    }
    // What the settings asked it.
    [[nodiscard]] QStringList asked()
    {
        return m_shell ? m_shell->asked : QStringList();
    }
    // The real store of the permissions, whose files are in the directory of the test.
    Q_INVOKABLE void startPermissions()
    {
        m_permissions.start(QStringLiteral("/usr/lib/xdg-permission-store"));
    }
    Q_INVOKABLE void stopPermissions()
    {
        m_permissions.terminate();
        m_permissions.waitForFinished();
    }
    Q_INVOKABLE void permit(const QString &table, const QString &id, const QString &application, const QString &answer)
    {
        Orla::PermissionStore(QDBusConnection::sessionBus()).write(table, id, application, {answer}, [] {});
    }
    // One of the files of the person, or what it has.
    Q_INVOKABLE [[nodiscard]] QUrl file(const QString &path) const
    {
        return QUrl::fromLocalFile(m_directory.filePath(QStringLiteral("home/") + path));
    }
    Q_INVOKABLE [[nodiscard]] QString contentOf(const QUrl &url) const
    {
        QFile file(url.toLocalFile());
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }
    Q_INVOKABLE void write(const QUrl &url, const QString &content) const
    {
        QFile file(url.toLocalFile());
        if (!file.open(QIODevice::WriteOnly) || file.write(content.toUtf8()) < 0) {
            qFatal("No file of the test");
        }
    }
    Q_INVOKABLE void remove(const QUrl &url) const
    {
        QFile::remove(url.toLocalFile());
    }
    // The window over another one, or null.
    Q_INVOKABLE [[nodiscard]] QWindow *over(QWindow *window) const
    {
        const QWindowList windows = QGuiApplication::topLevelWindows();
        const auto found = std::ranges::find_if(
            windows, [window](const QWindow *one) { return one->isVisible() && one->transientParent() == window; });
        return found == windows.end() ? nullptr : *found;
    }
    Q_INVOKABLE void forget()
    {
        if (m_shell) {
            m_shell->asked.clear();
        }
    }

private:
    QTemporaryDir m_directory;
    std::unique_ptr<OtherShell> m_shell;
    std::unique_ptr<OtherNotices> m_notices;
    QProcess m_permissions;
};
