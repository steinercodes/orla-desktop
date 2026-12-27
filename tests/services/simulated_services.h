#pragma once

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QtTest>

// The sound server of tests/support/simulated_services.py, and what another program would do with it. While this
// exists, the environment of the test leads to that server, and never to the one of the computer.
class SimulatedServices
{
public:
    SimulatedServices()
    {
        m_process.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        m_process.start(QStringLiteral("python3"), {QStringLiteral(ORLA_SIMULATED_SERVICES)});
        for (const QByteArray &line : answer()) {
            const qsizetype equals = line.indexOf('=');
            qputenv(line.first(equals).constData(), line.sliced(equals + 1));
        }
    }
    ~SimulatedServices()
    {
        m_process.closeWriteChannel();
        m_process.waitForFinished(10'000);
    }
    Q_DISABLE_COPY_MOVE(SimulatedServices)

    void obey(const QByteArray &command)
    {
        m_process.write(command + '\n');
        answer();
    }

    static QByteArray pactl(const QStringList &arguments)
    {
        QProcess process;
        process.start(QStringLiteral("pactl"), arguments);
        process.waitForFinished();
        if (process.exitCode() != 0) {
            qWarning() << "pactl" << arguments << process.readAllStandardError();
        }
        return process.readAllStandardOutput().trimmed();
    }
    // "sinks", "sources" or "sink-inputs", by name when they have one.
    static QJsonObject find(const QString &list, const QString &name)
    {
        const QJsonArray all =
            QJsonDocument::fromJson(pactl({QStringLiteral("-f"), QStringLiteral("json"), QStringLiteral("list"), list}))
                .array();
        for (const QJsonValueConstRef one : all) {
            if (one[QLatin1StringView("name")].toString() == name || name.isEmpty()) {
                return one.toObject();
            }
        }
        return {};
    }
    // Of each channel.
    static QList<int> volumes(const QJsonObject &object)
    {
        QList<int> result;
        const QJsonObject channels = object[QLatin1StringView("volume")].toObject();
        for (const QJsonValueConstRef channel : channels) {
            result.append(channel[QLatin1StringView("value_percent")].toString().chopped(1).toInt());
        }
        return result;
    }

private:
    QList<QByteArray> answer()
    {
        QList<QByteArray> lines;
        QElapsedTimer elapsed;
        elapsed.start();
        while (elapsed.elapsed() < 20'000) {
            if (!m_process.canReadLine() && !m_process.waitForReadyRead(1000)) {
                continue;
            }
            const QByteArray line = m_process.readLine().trimmed();
            if (line.isEmpty()) {
                return lines;
            }
            lines.append(line);
        }
        qFatal("The simulated services do not answer");
    }

    QProcess m_process;
};
