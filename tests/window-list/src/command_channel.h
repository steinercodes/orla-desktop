#pragma once

#include "window_list_model.h"

#include <QFile>
#include <QSocketNotifier>

namespace orla::proof {

// Line-based control over stdin/stdout so the integration test can drive the real model.
// Commands: list | activate ID | minimize ID | restore ID | close ID | move ID DESKTOP
class CommandChannel : public QObject
{
    Q_OBJECT

public:
    explicit CommandChannel(WindowListModel &model, QObject *parent = nullptr);

private:
    void readAvailable();
    [[nodiscard]] QByteArray execute(const QString &line);

    WindowListModel &m_model;
    QSocketNotifier m_notifier;
    QFile m_output;
    QByteArray m_pending;
};

} // namespace orla::proof
