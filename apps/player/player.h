#pragma once

#include "library.h"
#include "play_order.h"
#include "spectrum.h"

#include <QObject>
#include <QTimer>
#include <QVideoSink>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

namespace Orla
{
// Plays one file after the other. It does not belong to the window: the music goes on without it.
class Player : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The one of the stage, which may not be playing. Without one, its address is empty.
    Q_PROPERTY(Orla::Track track READ track NOTIFY trackChanged)
    Q_PROPERTY(bool playing READ isPlaying NOTIFY stateChanged)
    // It takes longer than somebody expects.
    Q_PROPERTY(bool loading READ isLoading NOTIFY stateChanged)
    // There is a picture for the stage.
    Q_PROPERTY(bool film READ isFilm NOTIFY stateChanged)
    // In milliseconds. The length is 0 while nobody knows it.
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(qint64 length READ length NOTIFY lengthChanged)
    Q_PROPERTY(bool shuffled READ isShuffled WRITE setShuffled NOTIFY orderChanged)
    // The same one again.
    Q_PROPERTY(bool repeats READ repeats WRITE setRepeats NOTIFY orderChanged)
    // There is another one to go to.
    Q_PROPERTY(bool canStep READ canStep NOTIFY orderChanged)
    Q_PROPERTY(Orla::Spectrum *spectrum READ spectrum CONSTANT)
    // Where the picture of a video goes.
    Q_PROPERTY(QVideoSink *screen READ screen WRITE setScreen NOTIFY screenChanged)

public:
    static constexpr qint64 startAgainAfter = 4000; // "Previous" goes to the beginning first.

    explicit Player(Library &library, QObject *parent = nullptr);
    ~Player() override;
    Q_DISABLE_COPY_MOVE(Player)
    static Player *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] const Track &track() const
    {
        return m_track;
    }
    [[nodiscard]] bool isPlaying() const
    {
        return m_isPlaying;
    }
    [[nodiscard]] bool isLoading() const
    {
        return m_isLoading;
    }
    [[nodiscard]] bool isFilm() const;
    [[nodiscard]] qint64 position() const;
    [[nodiscard]] qint64 length() const;
    [[nodiscard]] bool isShuffled() const
    {
        return m_order.isShuffled();
    }
    void setShuffled(bool shuffled);
    [[nodiscard]] bool repeats() const
    {
        return m_repeats;
    }
    void setRepeats(bool repeats);
    [[nodiscard]] bool canStep() const;
    [[nodiscard]] Spectrum *spectrum()
    {
        return &m_spectrum;
    }
    [[nodiscard]] QVideoSink *screen() const
    {
        return m_screen;
    }
    void setScreen(QVideoSink *screen);
    // For the window, because QML does not tell whether two addresses are the same one.
    Q_INVOKABLE [[nodiscard]] bool isOnStage(const QUrl &file) const
    {
        return !file.isEmpty() && file == m_track.url;
    }
    // Somebody stopped it, and nothing was chosen since then: the other places that show what plays have nothing to
    // show.
    [[nodiscard]] bool isStopped() const
    {
        return m_isStopped;
    }
    // From 0 to 1, only of this program.
    [[nodiscard]] double volume() const
    {
        return m_volume;
    }
    void setVolume(double volume);

    // One of the list. "plays" only shows it when it is false.
    Q_INVOKABLE void load(const QUrl &file, bool plays);
    // As somebody asked for them in another program: one of them, and then the list. Many of them, and only they play.
    // Returns how many of them Orla cannot play.
    Q_INVOKABLE int open(const QList<QUrl> &files);
    Q_INVOKABLE void play();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void toggle();
    // To the beginning, without a sound, and without its place in the rest of Orla.
    void stop();
    Q_INVOKABLE void seek(qint64 position);
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    // A video has nothing to do without a window.
    void windowClosed();
    // The music goes on without a window, or somebody may want to hear the rest of it.
    [[nodiscard]] bool isBusy() const
    {
        return m_isPlaying || m_patience.isActive();
    }

Q_SIGNALS:
    void trackChanged();
    void stateChanged();
    void positionChanged();
    void lengthChanged();
    void orderChanged();
    void screenChanged();
    void volumeChanged();
    void busyChanged();
    // The position is another one, and not because time went by.
    void sought();
    void failed(const Orla::Track &track);

private:
    // Only made for the first thing that plays: the library behind it takes a while to begin.
    struct Engine;

    // The ones that follow each other now.
    [[nodiscard]] QList<QUrl> queue() const;
    void prepare();
    void show(const QUrl &file, bool plays);
    void close();
    void begin();
    void follow();
    void end();
    void giveUp();
    void setPlaying(bool playing);
    void setLoading(bool loading);
    void openSound(bool open);

    Library &m_library;
    PlayOrder m_order;
    Spectrum m_spectrum;
    std::unique_ptr<Engine> m_engine;
    QVideoSink *m_screen = nullptr;
    Track m_track;
    QList<QUrl> m_chosen; // Only these play, when there are some.
    double m_volume = 1;
    qint64 m_wanted = 0;      // Where it begins, while the file is not open.
    int m_turn = 0;           // What another file still tells does not count.
    qsizetype m_failures = 0; // One after the other.
    bool m_isStopped = false;
    bool m_isPlaying = false; // Or it will, once it is open.
    bool m_isLoading = false;
    bool m_isOpening = false;
    bool m_isOpen = false;
    bool m_repeats = false;
    bool m_isFollowing = false; // Nobody asked for this one: the one before it ended.
    QTimer m_slow;
    QTimer m_patience;
    QTimer m_silence;
};
} // namespace Orla
