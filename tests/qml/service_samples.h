#pragma once

#include "simulated_services.h"

#include <QObject>

// Devices and programs for the tests of the interface, in services that only the test has.
class ServiceSamples : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // A line for tests/support/simulated_services.py.
    Q_INVOKABLE void obey(const QString &command)
    {
        services().obey(command.toUtf8());
    }
    // One for fake_system.py, such as ["network", "join", "Orla-Casa"].
    Q_INVOKABLE void tell(const QStringList &order)
    {
        obey(u"tell " + order.join(u'\t'));
    }
    // What another program would do.
    Q_INVOKABLE QString pactl(const QStringList &arguments) const
    {
        return QString::fromUtf8(SimulatedServices::pactl(arguments));
    }
    Q_INVOKABLE int volumeOf(const QString &output) const
    {
        return SimulatedServices::volumes(SimulatedServices::find(QStringLiteral("sinks"), output)).value(0, -1);
    }
    // A program that plays silence until the end of the test.
    Q_INVOKABLE void play(const QString &name)
    {
        auto *program = new QProcess(this);
        program->start(QStringLiteral("pacat"),
                       {QStringLiteral("--playback"), QStringLiteral("--client-name=") + name,
                        QStringLiteral("--property=application.name=") + name, QStringLiteral("/dev/zero")});
    }
    // An invented player: tests/support/fake_player.py.
    Q_INVOKABLE void startPlayer(const QStringList &lines)
    {
        m_player.start(QStringLiteral("python3"),
                       {QStringLiteral(ORLA_FAKE_PLAYER), QStringLiteral("orla"), QStringLiteral("Player")});
        if (playerCommand() != u"ready") {
            qFatal("No player");
        }
        tellPlayer(lines);
    }
    Q_INVOKABLE void tellPlayer(const QStringList &lines)
    {
        m_player.write(lines.join(u'\n').toUtf8() + '\n');
    }
    // The next command that it got.
    Q_INVOKABLE QString playerCommand()
    {
        return m_player.canReadLine() || m_player.waitForReadyRead(3000)
                   ? QString::fromUtf8(m_player.readLine()).trimmed()
                   : QString();
    }

    // A program without a window: tests/support/background_program.py. It ends with the test, or before.
    Q_INVOKABLE void startBackground(const QString &kind)
    {
        m_heard.clear();
        m_background.start(QStringLiteral("python3"), {QStringLiteral(ORLA_BACKGROUND_PROGRAM), kind});
        m_background.waitForStarted();
    }
    Q_INVOKABLE void tellBackground(const QString &line)
    {
        m_background.write(line.toUtf8() + '\n');
    }
    Q_INVOKABLE void endBackground()
    {
        m_background.closeWriteChannel();
        if (!m_background.waitForFinished(3000)) {
            m_background.kill();
            m_background.waitForFinished();
        }
        m_background.readAll();
    }
    // Whether it has been asked for this since it began, such as "Activate" or "event\", 1, \"clicked".
    Q_INVOKABLE bool backgroundHeard(const QString &what)
    {
        m_heard += m_background.readAllStandardOutput();
        return m_heard.contains('"' + what.toUtf8());
    }

    // Before the first program of the test asks for them.
    static SimulatedServices &services()
    {
        static SimulatedServices services;
        return services;
    }

private:
    QProcess m_player;
    QProcess m_background;
    QByteArray m_heard;
};
