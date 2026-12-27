#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

namespace Orla
{
// Opens "orla-clipboard", which keeps what was copied, and opens it again if it ends.
class ClipboardProgram : public QObject
{
    Q_OBJECT

public:
    explicit ClipboardProgram(QObject *parent = nullptr);
    ~ClipboardProgram() override;
    Q_DISABLE_COPY_MOVE(ClipboardProgram)

private:
    QProcess m_process;
    QTimer m_retry;
};
} // namespace Orla
