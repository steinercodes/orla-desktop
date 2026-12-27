#include "picture_answer.h"

#include <QRunnable>

#include <atomic>
#include <memory>

namespace Orla
{
namespace
{
using Flag = std::shared_ptr<std::atomic_bool>;

// Apart from the answer. Qt Quick deletes that one in its own thread as soon as it hears of the end, and this one is
// then still busy with the signal.
class Reader : public QObject, public QRunnable
{
    Q_OBJECT

public:
    Reader(std::function<QImage()> read, Flag cancelled) : m_read(std::move(read)), m_cancelled(std::move(cancelled)) {}

    void run() override
    {
        Q_EMIT done(*m_cancelled ? QImage() : m_read());
    }

Q_SIGNALS:
    void done(const QImage &image);

private:
    std::function<QImage()> m_read;
    Flag m_cancelled;
};

class Answer : public QQuickImageResponse
{
    Q_OBJECT

public:
    Answer(QThreadPool &threads, const std::function<QImage()> &read, QString complaint)
        : m_complaint(std::move(complaint))
    {
        auto *reader = new Reader(read, m_cancelled);
        // Always through the thread of this one, also so that nobody misses the end of a picture that is read at once.
        connect(reader, &Reader::done, this, &Answer::take, Qt::QueuedConnection);
        threads.start(reader);
    }

    void cancel() override
    {
        *m_cancelled = true;
    }
    [[nodiscard]] QQuickTextureFactory *textureFactory() const override
    {
        return QQuickTextureFactory::textureFactoryForImage(m_image);
    }
    [[nodiscard]] QString errorString() const override
    {
        return m_image.isNull() ? m_complaint : QString();
    }

private:
    void take(const QImage &image)
    {
        m_image = image;
        Q_EMIT finished();
    }

    QString m_complaint;
    Flag m_cancelled = std::make_shared<std::atomic_bool>(false);
    QImage m_image;
};
} // namespace

QQuickImageResponse *answerWith(QThreadPool &threads, const std::function<QImage()> &read, const QString &complaint)
{
    return new Answer(threads, read, complaint);
}
} // namespace Orla

#include "picture_answer.moc"
