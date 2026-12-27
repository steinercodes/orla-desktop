#pragma once

#include "notice_commands.h"
#include "notices.h"

#include <KSharedConfig>
#include <QColor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDate>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QTemporaryDir>

#include <memory>

using namespace Qt::StringLiterals;

// The other side of the application: the real server and commands of the shell, on connections of their own, and a
// program that sends notices. What a click would open is only remembered.
class NoticeShell : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int unread READ unread NOTIFY changed)
    Q_PROPERTY(QStringList told READ told NOTIFY changed)

public:
    explicit NoticeShell(QQmlEngine *engine) : QObject(engine), m_engine(engine)
    {
        // As the application itself.
        QGuiApplication::setDesktopFileName(u"org.orla.Notices"_s);
        start(u"{}"_s);
    }
    ~NoticeShell() override
    {
        stop();
        QDBusConnection::disconnectFromBus(u"notice-program"_s);
    }
    Q_DISABLE_COPY_MOVE(NoticeShell)

    [[nodiscard]] int count() const
    {
        return m_notices ? m_notices->count() : 0;
    }
    [[nodiscard]] int unread() const
    {
        return m_notices ? m_notices->unread() : 0;
    }
    [[nodiscard]] QStringList told() const
    {
        return m_told;
    }

    // With what was stored: the text of a file of NoticeHistory.
    Q_INVOKABLE void start(const QString &history)
    {
        stop();
        m_told.clear();
        QFile file(m_folder.filePath(u"notices.json"_s));
        if (file.open(QIODevice::WriteOnly)) {
            file.write(history.toUtf8());
            file.close();
        }
        QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"notice-shell"_s);
        // As another process, which reads what the application changes.
        m_preferences =
            std::make_unique<Orla::NoticePreferences>(KSharedConfig::openConfig(u"orlarc"_s, KConfig::SimpleConfig));
        m_notices = std::make_unique<Orla::Notices>(bus, m_preferences.get(), file.fileName());
        m_notices->setIdentify([](const QString &entry, const QString &name) {
            const QHash<QString, QString> known{{u"org.orla.Files"_s, u"Arquivos"_s},
                                                {u"org.orla.Notices"_s, u"Avisos"_s}};
            return known.contains(entry) ? Orla::NoticeSender{.application = entry + ".desktop"_L1,
                                                              .name = known[entry],
                                                              .icon = entry.section(u'.', -1).toLower(),
                                                              .ownIcon = true}
                                         : Orla::NoticeSender{.application = {}, .name = name};
        });
        m_commands = std::make_unique<Orla::NoticeCommands>(bus, m_notices.get());
        connect(m_notices.get(), &Orla::Notices::changed, this, &NoticeShell::changed);
        connect(m_commands.get(), &Orla::NoticeCommands::openRequested, this, [this](const QString &id) {
            const QString title = m_notices->named(id).title;
            if (!m_notices->open(id)) {
                tell(u"open "_s + title);
            }
        });
        connect(m_commands.get(), &Orla::NoticeCommands::choiceRequested, this,
                [this](const QString &id, const QString &action) {
                    tell(u"choose %1 %2"_s.arg(action, m_notices->named(id).title));
                    m_notices->choose(id, action);
                });
        bus.registerObject(u"/org/orla/Shell"_s, u"org.orla.Shell"_s, this, QDBusConnection::ExportScriptableSlots);
        bus.registerService(u"org.orla.Shell"_s);
        Q_EMIT changed();
    }
    Q_INVOKABLE void stop()
    {
        m_commands.reset();
        m_notices.reset();
        m_preferences.reset();
        QDBusConnection::disconnectFromBus(u"notice-shell"_s);
        Q_EMIT changed();
    }
    // Every notice of a program that goes on being there. "about" may have "entry", "actions" and "picture".
    Q_INVOKABLE void send(const QString &sender, const QString &title, const QString &body,
                          const QVariantMap &about = {})
    {
        constexpr auto service = "org.freedesktop.Notifications"_L1;
        QVariantMap hints;
        if (about.contains(u"entry"_s)) {
            hints.insert(u"desktop-entry"_s, about[u"entry"_s]);
        }
        QString icon;
        if (about.contains(u"picture"_s)) {
            QImage picture(64, 64, QImage::Format_RGB32);
            picture.fill(QColor(about[u"picture"_s].toString()));
            icon = m_folder.filePath(u"picture.png"_s);
            picture.save(icon);
        }
        QDBusMessage call =
            QDBusMessage::createMethodCall(service, u"/org/freedesktop/Notifications"_s, service, u"Notify"_s);
        call.setArguments({sender, 0U, icon, title, body, about[u"actions"_s].toStringList(), hints, -1});
        m_program.send(call);
    }
    // The ones of tests/visual/notices.json, from these applications in their order.
    Q_INVOKABLE [[nodiscard]] QString history(const QStringList &applications) const
    {
        QFile file(QStringLiteral(ORLA_VISUAL_DIR "/notices.json"));
        if (!file.open(QIODevice::ReadOnly)) {
            return {};
        }
        QJsonObject content = QJsonDocument::fromJson(file.readAll()).object();
        QJsonArray notices = content["notices"_L1].toArray();
        for (qsizetype i = 0; i < std::min(notices.size(), applications.size()); ++i) {
            QJsonObject one = notices[i].toObject();
            one["sender"_L1] = "name:"_L1 + applications[i];
            one["name"_L1] = applications[i];
            notices[i] = one;
        }
        content["notices"_L1] = notices;
        return QString::fromUtf8(QJsonDocument(content).toJson(QJsonDocument::Compact));
    }

public Q_SLOTS:
    // Of org.orla.Shell.
    Q_SCRIPTABLE void OpenSettings(const QString &section, const QString &token)
    {
        Q_UNUSED(token)
        tell(u"settings "_s + section);
    }

Q_SIGNALS:
    void changed();

private:
    void tell(const QString &what)
    {
        m_told.append(what);
        Q_EMIT changed();
    }

    QQmlEngine *m_engine;
    QTemporaryDir m_folder;
    QStringList m_told;
    std::unique_ptr<Orla::NoticePreferences> m_preferences;
    std::unique_ptr<Orla::Notices> m_notices;
    std::unique_ptr<Orla::NoticeCommands> m_commands;
    QDBusConnection m_program = QDBusConnection::connectToBus(QDBusConnection::SessionBus, u"notice-program"_s);
};
