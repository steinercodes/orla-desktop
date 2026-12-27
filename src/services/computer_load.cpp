#include "computer_load.h"

#include "nvidia_library.h"

#include <QQmlEngine>
#include <QtConcurrentRun>

namespace Orla
{
ComputerLoad::ComputerLoad(MakeReader makeReader, QObject *parent)
    : QObject(parent), m_makeReader(std::move(makeReader))
{
    m_thread.setMaxThreadCount(1);
    m_next.setSingleShot(true);
    connect(&m_next, &QTimer::timeout, this, &ComputerLoad::read);
}

ComputerLoad *ComputerLoad::create(QQmlEngine *engine, QJSEngine *)
{
    const auto makeReader = [] {
        // Opened by the first question about such a card, and closed with the reader.
        return std::make_shared<LoadReader>(
            QString(), [library = std::shared_ptr<NvidiaLibrary>()](const QString &address) mutable {
                library = library ? library : std::make_shared<NvidiaLibrary>();
                return library->read(address);
            });
    };
    return new ComputerLoad(makeReader, engine);
}

void ComputerLoad::setActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    m_begins = active;
    ++m_round;
    m_next.stop();
    if (active) {
        m_reader = m_makeReader();
        read();
    } else {
        // Closing the library of a card may take a moment too.
        m_thread.start([reader = std::exchange(m_reader, nullptr)] {});
    }
    Q_EMIT activeChanged();
}

void ComputerLoad::read()
{
    // The next one waits for this: what does not answer is not asked again.
    QtConcurrent::run(&m_thread, [reader = m_reader] {
        return reader->read();
    }).then(this, [this, round = m_round](const LoadValues &values) {
        if (round == m_round) {
            take(values);
        }
    });
}

void ComputerLoad::take(const LoadValues &values)
{
    const bool begins = std::exchange(m_begins, false);
    m_next.start(begins ? firstPace : m_saving ? savingPace : usualPace);
    if (!begins && (!m_known || m_values != values)) {
        m_known = true;
        m_values = values;
        Q_EMIT changed();
    }
}
} // namespace Orla
