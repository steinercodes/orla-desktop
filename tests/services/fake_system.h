#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QProcess>
#include <QTest>

namespace Orla
{
// tests/support/fake_system.py: invented services on the bus of the test.
class FakeSystem
{
public:
    explicit FakeSystem(const QStringList &services)
    {
        m_process.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        m_process.start(QStringLiteral("python3"), QStringList{QStringLiteral(ORLA_FAKE_SYSTEM)} + services);
        if (read() != QJsonArray{QStringLiteral("ready")}) {
            qFatal("No services");
        }
    }
    ~FakeSystem()
    {
        m_process.closeWriteChannel();
        m_process.waitForFinished();
    }
    Q_DISABLE_COPY_MOVE(FakeSystem)

    // It was carried out when this returns. Meanwhile the program that is tested stands still.
    void tell(const QStringList &order)
    {
        m_process.write(order.join(u'\t').toUtf8() + '\n');
        while (true) {
            while (!m_process.canReadLine()) {
                if (!m_process.waitForReadyRead(10'000)) {
                    qFatal("The invented services did not carry out %s", qUtf8Printable(order.join(u' ')));
                }
            }
            const QJsonArray one = QJsonDocument::fromJson(m_process.readLine()).array();
            if (one == QJsonArray{QStringLiteral("obeyed")}) {
                return;
            }
            m_asked.append(one);
        }
    }
    // The next thing that a program asked from a service. Empty after a while without any.
    QJsonArray read(int patience = 5000)
    {
        if (!m_asked.isEmpty()) {
            return m_asked.takeFirst();
        }
        // The program that is tested lives in this same thread, so it has to go on meanwhile.
        return QTest::qWaitFor([this] { return m_process.canReadLine(); }, patience)
                   ? QJsonDocument::fromJson(m_process.readLine()).array()
                   : QJsonArray();
    }
    // The next one of this kind, leaving out those before it.
    QJsonArray next(const QString &what)
    {
        QJsonArray one = read();
        while (!one.isEmpty() && one.at(1).toString() != what) {
            one = read();
        }
        return one;
    }

private:
    QProcess m_process;
    // What came while it waited for something else.
    QList<QJsonArray> m_asked;
};
} // namespace Orla
