#pragma once

#include "sound_state.h"

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QTimer>

#include <pulse/pulseaudio.h>

#include <memory>
#include <optional>

namespace Orla
{
// Talks to the sound server in a thread of libpulse, so that a server that does not answer never stops the interface.
// All of its functions and signals belong to the thread of the object.
class SoundServer : public QObject
{
    Q_OBJECT

public:
    enum class Target : std::uint8_t { Output, Input, Program };
    // Percent, only for an output. The others go up to 100.
    static constexpr int loudest = 150;

    explicit SoundServer(QObject *parent = nullptr);
    ~SoundServer() override;
    Q_DISABLE_COPY_MOVE(SoundServer)

    [[nodiscard]] const SoundState &state() const
    {
        return m_state;
    }

    // What was asked is in the state at once, and goes to the server as soon as it can take it.
    void setVolume(Target target, const QString &id, int percent);
    void setMuted(Target target, const QString &id, bool muted);
    void setBalance(const QString &output, int balance);
    void use(Target target, const QString &id);

    // How loud the output in use is now, about 25 times each second, only while this is on.
    void setMetering(bool metering);

    // Samples of 32 bits, 48000 for each second, in one channel. "percent" is relative to the output.
    void play(const QByteArray &samples, int percent);

Q_SIGNALS:
    void changed();
    void levelChanged(double level);

private:
    // What was asked for one device or program. While the server works on it, a newer value waits for its turn.
    struct Change {
        Target target;
        QString id;
        std::optional<int> volume{};
        std::optional<bool> muted{};
        std::optional<int> balance{};
    };
    struct Channels {
        std::uint32_t index = 0;
        pa_cvolume volume{};
        pa_channel_map map{};
    };
    // A program that is connected. Many of its streams only tell their own name.
    struct Client {
        QString application{};
        QString name{};
        QString binary{};
        QString icon{};
    };
    // What one reading of the server found.
    struct Reading {
        SoundState state{};
        QHash<QString, Channels> outputs{};
        QHash<QString, Channels> inputs{};
        QHash<QString, QList<Channels>> programs{};
        QHash<std::uint32_t, Client> clients{};
        QString output{};
        QString input{};
    };

    void connectToServer();
    void disconnectFromServer();
    void lose();
    void take(const Reading &reading);
    void change(const Change &change);
    void show(const Change &change);
    void sendNext();
    void arrived(bool accepted);
    void startMeter();
    void stopMeter();
    // Runs in the thread of the object, unless the connection of now was left before.
    template <typename Function>
    void later(Function function);

    // In the thread of the server.
    void read();
    void finishReading();
    static void contextChanged(pa_context *context, void *self);
    static void serverChanged(pa_context *context, pa_subscription_event_type_t event, std::uint32_t index, void *self);
    static void changeArrived(pa_context *context, int accepted, void *self);
    static void readServer(pa_context *context, const pa_server_info *info, void *self);
    static void readOutput(pa_context *context, const pa_sink_info *info, int end, void *self);
    static void readInput(pa_context *context, const pa_source_info *info, int end, void *self);
    static void readClient(pa_context *context, const pa_client_info *info, int end, void *self);
    static Client clientOf(const pa_proplist *properties);
    static void readStream(pa_context *context, const pa_sink_input_info *info, int end, void *self);
    static void readPeak(pa_stream *stream, std::size_t size, void *self);

    pa_threaded_mainloop *m_loop = nullptr;
    pa_context *m_context = nullptr;
    pa_stream *m_meter = nullptr;
    QTimer m_retry;
    QTimer m_answer; // A server that takes longer than this is treated as one that left.
    SoundState m_state;
    Reading m_known;
    QList<Change> m_changes;
    std::optional<Change> m_sent;
    int m_waiting = 0; // Answers for the change that was sent.
    QString m_metered;
    bool m_metering = false;

    // Changed by the thread of the object only while it holds the other one.
    int m_connection = 0;

    // Only for the thread of the server.
    Reading m_reading;
    bool m_busy = false;
    bool m_again = false;
};
} // namespace Orla
