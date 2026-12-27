#pragma once

#include <QFile>
#include <QObject>
#include <QSocketNotifier>

namespace orla::proof {

// Lets the integration test read and change properties of one object, line by line over stdin/stdout.
// Commands: get NAME | set NAME JSON_VALUE. Every reply is a JSON array with the current value.
class PropertyChannel : public QObject
{
    Q_OBJECT

public:
    explicit PropertyChannel(QObject &target, QObject *parent = nullptr);

private:
    void readAvailable();
    [[nodiscard]] QByteArray execute(const QByteArray &line);

    QObject &m_target;
    QSocketNotifier m_notifier;
    QFile m_output;
    QByteArray m_pending;
};

} // namespace orla::proof
