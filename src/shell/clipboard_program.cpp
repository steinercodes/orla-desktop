#include "clipboard_program.h"

#include "own_files.h"

#include <QLoggingCategory>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_LOGGING_CATEGORY(lcClipboard, "orla.shell.clipboard")

namespace Orla
{
ClipboardProgram::ClipboardProgram(QObject *parent) : QObject(parent)
{
    m_process.setProgram(helperProgram(u"orla-clipboard"_s));
    m_process.setStandardOutputFile(QProcess::nullDevice());
    m_process.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    m_retry.setSingleShot(true);
    m_retry.setInterval(30s);
    connect(&m_retry, &QTimer::timeout, &m_process, [this] { m_process.start(); });
    const auto later = [this] {
        qCWarning(lcClipboard) << "What is copied is not kept for now:" << m_process.errorString();
        m_retry.start();
    };
    connect(&m_process, &QProcess::finished, this, later);
    connect(&m_process, &QProcess::errorOccurred, this, [later](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            later();
        }
    });
    m_process.start();
}

ClipboardProgram::~ClipboardProgram()
{
    m_process.disconnect(this);
    // It leaves by itself when nothing more can come.
    m_process.closeWriteChannel();
    if (m_process.state() != QProcess::NotRunning && !m_process.waitForFinished(1000)) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}
} // namespace Orla
