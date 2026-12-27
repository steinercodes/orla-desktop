#include "sound_filter.h"

#include "own_files.h"

#include <QLoggingCategory>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_DECLARE_LOGGING_CATEGORY(lcSound)

namespace Orla
{
SoundFilter::SoundFilter(QObject *parent) : QObject(parent)
{
    m_process.setProgram(helperProgram(u"orla-sound-filter"_s));
    m_process.setStandardOutputFile(QProcess::nullDevice());
    m_process.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    m_retry.setSingleShot(true);
    m_retry.setInterval(5s);
    connect(&m_retry, &QTimer::timeout, this, &SoundFilter::update);
    connect(this, &SoundFilter::changed, this, &SoundFilter::update);
    // Only when Qt has nothing more to do with the old one: it may begin again at once.
    connect(&m_process, &QProcess::finished, this, &SoundFilter::ended);
    connect(
        &m_process, &QProcess::errorOccurred, this,
        [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                ended();
            }
        },
        Qt::QueuedConnection);
}

SoundFilter::~SoundFilter()
{
    m_process.disconnect(this);
    // It leaves by itself when nothing more can come.
    m_process.closeWriteChannel();
    if (m_process.state() != QProcess::NotRunning && !m_process.waitForFinished(1000)) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
}

void SoundFilter::ended()
{
    m_sent.clear();
    const bool asked = std::exchange(m_leaving, false);
    if (!isNeeded()) {
        return;
    }
    if (asked) {
        update();
    } else {
        qCWarning(lcSound) << "The equalizer ended. The sound goes on without it";
        m_retry.start();
    }
}

bool SoundFilter::isNeeded() const
{
    return m_available && (m_mono || std::ranges::any_of(m_gains, [](int gain) { return gain != 0; }));
}

void SoundFilter::update()
{
    if (!isNeeded()) {
        m_retry.stop();
        if (m_process.state() != QProcess::NotRunning && !m_leaving) {
            m_leaving = true;
            m_process.closeWriteChannel();
        }
        return;
    }
    if (m_leaving || m_retry.isActive()) {
        return;
    }
    if (m_process.state() == QProcess::NotRunning) {
        m_process.start();
    }
    // One line for each change: the five gains, and whether both sides are the same.
    QByteArray line;
    for (const int gain : std::as_const(m_gains)) {
        line += QByteArray::number(gain) + ' ';
    }
    line += m_mono ? "1\n" : "0\n";
    if (line != m_sent) {
        m_sent = line;
        m_process.write(line);
    }
}
} // namespace Orla
