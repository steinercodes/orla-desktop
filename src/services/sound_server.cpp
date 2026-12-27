#include "sound_server.h"

#include <QLoggingCategory>

#include <algorithm>
#include <cstring>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_LOGGING_CATEGORY(lcSound, "orla.sound")

namespace Orla
{
namespace
{
constexpr int samplesEachSecond = 48'000;
constexpr int peaksEachSecond = 25;

// libpulse only allows calls from outside of its thread while it waits.
class Hold
{
public:
    explicit Hold(pa_threaded_mainloop *loop) : m_loop(loop)
    {
        pa_threaded_mainloop_lock(m_loop);
    }
    ~Hold()
    {
        pa_threaded_mainloop_unlock(m_loop);
    }
    Q_DISABLE_COPY_MOVE(Hold)

private:
    pa_threaded_mainloop *m_loop;
};

// Every request that nobody waits for here.
void forget(pa_operation *operation)
{
    if (operation) {
        pa_operation_unref(operation);
    }
}

QString textOf(const pa_proplist *properties, const char *name)
{
    return QString::fromUtf8(pa_proplist_gets(properties, name));
}

QString firstOf(std::initializer_list<QString> texts)
{
    const auto *const found = std::ranges::find_if(texts, [](const QString &text) { return !text.isEmpty(); });
    return found == texts.end() ? QString() : *found;
}

pa_volume_t volumeOf(int percent)
{
    return static_cast<pa_volume_t>(PA_VOLUME_NORM / 100.0 * percent);
}

int percentOf(const pa_cvolume &volume)
{
    return qRound(100.0 * pa_cvolume_max(&volume) / PA_VOLUME_NORM);
}

// As the server has it, or as the one of "before" when it is silent and does not tell.
int balanceOf(const pa_cvolume &volume, const pa_channel_map &map, int before)
{
    return pa_cvolume_max(&volume) == PA_VOLUME_MUTED
               ? before
               : qRound(100 * static_cast<double>(pa_cvolume_get_balance(&volume, &map)));
}

QString kindOf(const pa_proplist *properties, std::optional<std::uint32_t> port)
{
    const QString bus = textOf(properties, PA_PROP_DEVICE_BUS);
    if (bus == "bluetooth"_L1 || textOf(properties, PA_PROP_DEVICE_API) == "bluez5"_L1) {
        return u"bluetooth"_s;
    }
    const auto is = [port](auto... types) { return port && ((*port == static_cast<std::uint32_t>(types)) || ...); };
    if (is(PA_DEVICE_PORT_TYPE_HEADPHONES, PA_DEVICE_PORT_TYPE_HEADSET)) {
        return u"headphones"_s;
    }
    if (is(PA_DEVICE_PORT_TYPE_HDMI, PA_DEVICE_PORT_TYPE_TV, PA_DEVICE_PORT_TYPE_VIDEO) ||
        textOf(properties, PA_PROP_DEVICE_ICON_NAME).startsWith("video-display"_L1)) {
        return u"screen"_s;
    }
    if (bus == "usb"_L1) {
        return u"usb"_s;
    }
    return is(PA_DEVICE_PORT_TYPE_NETWORK) ? u"network"_s : u"computer"_s;
}

// The server calls a device by its card and its format. These are the names that a person knows.
template <typename Info>
QString nameOf(const Info &info, const QString &kind)
{
    const QString whole = QString::fromUtf8(info.description);
    const QString port = info.active_port ? QString::fromUtf8(info.active_port->description) : QString();
    if (kind == "screen"_L1) {
        return firstOf({textOf(info.proplist, "node.nick"), whole});
    }
    if (kind == "computer"_L1 || kind == "headphones"_L1) {
        return firstOf({port, whole});
    }
    return firstOf({textOf(info.proplist, PA_PROP_DEVICE_DESCRIPTION), whole});
}

// Nothing is connected to it.
template <typename Info>
bool isEmpty(const Info &info)
{
    return info.active_port && info.active_port->available == PA_PORT_AVAILABLE_NO;
}

template <typename Info>
SoundDevice deviceOf(const Info &info)
{
    SoundDevice device{
        .id = QString::fromUtf8(info.name),
        .kind = kindOf(info.proplist, info.active_port ? std::optional(info.active_port->type) : std::nullopt),
        .volume = percentOf(info.volume),
        .muted = info.mute != 0,
        .balance = balanceOf(info.volume, info.channel_map, 0),
        .hasBalance = pa_channel_map_can_balance(&info.channel_map) != 0};
    device.name = nameOf(info, device.kind);
    return device;
}

QList<SoundDevice> &devicesOf(SoundState &state, SoundServer::Target target)
{
    return target == SoundServer::Target::Input ? state.inputs : state.outputs;
}
} // namespace

SoundServer::SoundServer(QObject *parent) : QObject(parent), m_loop(pa_threaded_mainloop_new())
{
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &SoundServer::connectToServer);
    m_answer.setSingleShot(true);
    m_answer.setInterval(5s);
    connect(&m_answer, &QTimer::timeout, this, [this] {
        qCWarning(lcSound) << "The sound server does not answer";
        lose();
    });
    if (!m_loop || pa_threaded_mainloop_start(m_loop) < 0) {
        qCCritical(lcSound) << "Without a thread for the sound";
        return;
    }
    connectToServer();
}

SoundServer::~SoundServer()
{
    if (m_loop) {
        disconnectFromServer();
        pa_threaded_mainloop_stop(m_loop);
        pa_threaded_mainloop_free(m_loop);
    }
}

template <typename Function>
void SoundServer::later(Function function)
{
    QMetaObject::invokeMethod(
        this,
        [this, connection = m_connection, function = std::move(function)] {
            if (connection == m_connection) {
                function();
            }
        },
        Qt::QueuedConnection);
}

void SoundServer::connectToServer()
{
    disconnectFromServer();
    const Hold hold(m_loop);
    pa_proplist *about = pa_proplist_new();
    pa_proplist_sets(about, PA_PROP_APPLICATION_NAME, "Orla");
    pa_proplist_sets(about, PA_PROP_APPLICATION_ID, "org.orla.Shell");
    m_context = pa_context_new_with_proplist(pa_threaded_mainloop_get_api(m_loop), "Orla", about);
    pa_proplist_free(about);
    pa_context_set_state_callback(m_context, contextChanged, this);
    if (pa_context_connect(m_context, nullptr, PA_CONTEXT_NOAUTOSPAWN, nullptr) < 0) {
        later([this] { lose(); });
    }
}

void SoundServer::disconnectFromServer()
{
    const Hold hold(m_loop);
    ++m_connection;
    m_busy = false;
    m_again = false;
    if (m_meter) {
        pa_stream_set_read_callback(m_meter, nullptr, nullptr);
        pa_stream_unref(std::exchange(m_meter, nullptr));
        m_metered.clear();
    }
    if (m_context) {
        pa_context_set_state_callback(m_context, nullptr, nullptr);
        pa_context_set_subscribe_callback(m_context, nullptr, nullptr);
        pa_context_disconnect(m_context);
        pa_context_unref(std::exchange(m_context, nullptr));
    }
}

void SoundServer::lose()
{
    disconnectFromServer();
    m_answer.stop();
    m_changes.clear();
    m_sent.reset();
    m_waiting = 0;
    m_known = {};
    m_retry.start(2s);
    if (std::exchange(m_state, {}) != SoundState{}) {
        Q_EMIT changed();
    }
    Q_EMIT levelChanged(0);
}

void SoundServer::contextChanged(pa_context *context, void *self)
{
    auto *server = static_cast<SoundServer *>(self);
    switch (pa_context_get_state(context)) {
    case PA_CONTEXT_READY:
        pa_context_set_subscribe_callback(context, serverChanged, self);
        forget(pa_context_subscribe(
            context,
            static_cast<pa_subscription_mask_t>(PA_SUBSCRIPTION_MASK_SERVER | PA_SUBSCRIPTION_MASK_SINK |
                                                PA_SUBSCRIPTION_MASK_SOURCE | PA_SUBSCRIPTION_MASK_SINK_INPUT),
            nullptr, nullptr));
        server->read();
        break;
    case PA_CONTEXT_FAILED:
    case PA_CONTEXT_TERMINATED:
        server->later([server] { server->lose(); });
        break;
    default:
        break;
    }
}

void SoundServer::serverChanged(pa_context *, pa_subscription_event_type_t, std::uint32_t, void *self)
{
    static_cast<SoundServer *>(self)->read();
}

// Everything at once: the answers are small, and only one reading happens at a time.
void SoundServer::read()
{
    if (std::exchange(m_busy, true)) {
        m_again = true;
        return;
    }
    m_reading = {};
    forget(pa_context_get_server_info(m_context, readServer, this));
    forget(pa_context_get_sink_info_list(m_context, readOutput, this));
    forget(pa_context_get_source_info_list(m_context, readInput, this));
    forget(pa_context_get_client_info_list(m_context, readClient, this));
    forget(pa_context_get_sink_input_info_list(m_context, readStream, this));
}

void SoundServer::readServer(pa_context *, const pa_server_info *info, void *self)
{
    if (info) {
        Reading &reading = static_cast<SoundServer *>(self)->m_reading;
        reading.output = QString::fromUtf8(info->default_sink_name);
        reading.input = QString::fromUtf8(info->default_source_name);
    }
}

void SoundServer::readOutput(pa_context *, const pa_sink_info *info, int end, void *self)
{
    // The server itself puts a "smart" filter, as the equalizer, before the output that is in use. And without any
    // device it has one of its own, that nobody hears.
    if (end != 0 || pa_proplist_contains(info->proplist, "filter.smart") || qstrcmp(info->name, "auto_null") == 0) {
        return;
    }
    Reading &reading = static_cast<SoundServer *>(self)->m_reading;
    SoundDevice device = deviceOf(*info);
    device.inUse = device.id == reading.output;
    if (device.inUse || !isEmpty(*info)) {
        reading.outputs.insert(device.id, {info->index, info->volume, info->channel_map});
        reading.state.outputs.append(device);
    }
}

void SoundServer::readInput(pa_context *, const pa_source_info *info, int end, void *self)
{
    // Every output also is an input, for programs that record what is playing.
    if (end != 0 || info->monitor_of_sink != PA_INVALID_INDEX || pa_proplist_contains(info->proplist, "filter.smart")) {
        return;
    }
    Reading &reading = static_cast<SoundServer *>(self)->m_reading;
    SoundDevice device = deviceOf(*info);
    device.inUse = device.id == reading.input;
    if (device.inUse || !isEmpty(*info)) {
        reading.inputs.insert(device.id, {info->index, info->volume, info->channel_map});
        reading.state.inputs.append(device);
    }
}

SoundServer::Client SoundServer::clientOf(const pa_proplist *properties)
{
    return {.application = textOf(properties, PA_PROP_APPLICATION_ID),
            .name = textOf(properties, PA_PROP_APPLICATION_NAME),
            .binary = textOf(properties, PA_PROP_APPLICATION_PROCESS_BINARY),
            .icon = textOf(properties, PA_PROP_APPLICATION_ICON_NAME)};
}

void SoundServer::readClient(pa_context *, const pa_client_info *info, int end, void *self)
{
    if (end == 0) {
        static_cast<SoundServer *>(self)->m_reading.clients.insert(info->index, clientOf(info->proplist));
    }
}

void SoundServer::readStream(pa_context *, const pa_sink_input_info *info, int end, void *self)
{
    auto *server = static_cast<SoundServer *>(self);
    if (end != 0) {
        server->finishReading();
        return;
    }
    // Neither the sounds of Orla itself nor what a filter sends on.
    const Client own = clientOf(info->proplist);
    const Client client = server->m_reading.clients.value(info->client);
    const QString application = firstOf({own.application, client.application});
    if (info->has_volume == 0 || application == "org.orla.Shell"_L1 ||
        pa_proplist_contains(info->proplist, "node.link-group")) {
        return;
    }
    const QString binary = firstOf({own.binary, client.binary});
    const QString name = firstOf({own.name, client.name});
    const QString id = firstOf({application, binary, name, QString::number(info->index)});
    const Channels channels{info->index, info->volume, info->channel_map};
    server->m_reading.programs[id].append(channels);
    QList<SoundProgram> &programs = server->m_reading.state.programs;
    const int volume = percentOf(info->volume);
    const bool muted = info->mute != 0;
    if (const auto known = std::ranges::find(programs, id, &SoundProgram::id); known != programs.end()) {
        known->volume = std::max(known->volume, volume);
        known->muted = known->muted && muted;
        return;
    }
    programs.append({.id = id,
                     .name = firstOf({name, binary, QString::fromUtf8(info->name)}),
                     .icon = firstOf({own.icon, client.icon, application, binary}),
                     .process = {.entry = application, .program = binary},
                     .volume = volume,
                     .muted = muted});
}

void SoundServer::finishReading()
{
    m_reading.state.available = true;
    later([this, reading = std::exchange(m_reading, {})] { take(reading); });
    m_busy = false;
    if (std::exchange(m_again, false)) {
        read();
    }
}

void SoundServer::take(const Reading &reading)
{
    SoundState before = std::exchange(m_state, reading.state);
    m_known = reading;
    for (SoundDevice &device : m_state.outputs) {
        const auto known = std::ranges::find(before.outputs, device.id, &SoundDevice::id);
        if (device.volume == 0 && known != before.outputs.end()) {
            device.balance = known->balance;
        }
    }
    // What is still on its way is newer than what the server had.
    if (m_sent) {
        show(*m_sent);
    }
    for (const Change &change : std::as_const(m_changes)) {
        show(change);
    }
    if (m_state != before) {
        Q_EMIT changed();
    }
    startMeter();
}

void SoundServer::show(const Change &change)
{
    const auto apply = [&change](auto &items) {
        if (const auto item = std::ranges::find(items, change.id, [](const auto &one) { return one.id; });
            item != items.end()) {
            item->volume = change.volume.value_or(item->volume);
            item->muted = change.muted.value_or(item->muted);
            if constexpr (requires { item->balance; }) {
                item->balance = change.balance.value_or(item->balance);
            }
        }
    };
    if (change.target == Target::Program) {
        apply(m_state.programs);
    } else {
        apply(devicesOf(m_state, change.target));
    }
}

void SoundServer::setVolume(Target target, const QString &id, int percent)
{
    change({.target = target, .id = id, .volume = std::clamp(percent, 0, target == Target::Output ? loudest : 100)});
}

void SoundServer::setMuted(Target target, const QString &id, bool muted)
{
    change({.target = target, .id = id, .muted = muted});
}

void SoundServer::setBalance(const QString &output, int balance)
{
    change({.target = Target::Output, .id = output, .balance = std::clamp(balance, -100, 100)});
}

void SoundServer::change(const Change &change)
{
    if (!m_state.available) {
        return;
    }
    const auto waiting = std::ranges::find_if(
        m_changes, [&change](const Change &other) { return other.target == change.target && other.id == change.id; });
    if (waiting == m_changes.end()) {
        m_changes.append(change);
    } else {
        waiting->volume = change.volume ? change.volume : waiting->volume;
        waiting->muted = change.muted ? change.muted : waiting->muted;
        waiting->balance = change.balance ? change.balance : waiting->balance;
    }
    const SoundState before = m_state;
    show(change);
    if (m_state != before) {
        Q_EMIT changed();
    }
    sendNext();
}

void SoundServer::sendNext()
{
    if (m_sent || m_changes.isEmpty()) {
        return;
    }
    m_sent = m_changes.takeFirst();
    const Change &change = *m_sent;
    const auto count = [this](pa_operation *operation) {
        m_waiting += operation ? 1 : 0;
        forget(operation);
    };
    // Between the channels only the balance changes, and that to the one that the person sees, which may be newer than
    // the last reading.
    const auto mixed = [&change](Channels channels, std::optional<int> balance) {
        if (change.volume && pa_cvolume_max(&channels.volume) == PA_VOLUME_MUTED) {
            pa_cvolume_set(&channels.volume, channels.volume.channels, volumeOf(*change.volume));
        } else if (change.volume) {
            pa_cvolume_scale(&channels.volume, volumeOf(*change.volume));
        }
        if (balance && balanceOf(channels.volume, channels.map, *balance) != *balance) {
            pa_cvolume_set_balance(&channels.volume, &channels.map, static_cast<float>(*balance) / 100);
        }
        return channels.volume;
    };
    const bool mixes = change.volume || change.balance;
    {
        const Hold hold(m_loop);
        if (change.target == Target::Program) {
            for (const Channels &channels : m_known.programs.value(change.id)) {
                if (mixes) {
                    const pa_cvolume volume = mixed(channels, std::nullopt);
                    count(pa_context_set_sink_input_volume(m_context, channels.index, &volume, changeArrived, this));
                }
                if (change.muted) {
                    count(
                        pa_context_set_sink_input_mute(m_context, channels.index, *change.muted, changeArrived, this));
                }
            }
        } else {
            const bool output = change.target == Target::Output;
            const auto &all = output ? m_known.outputs : m_known.inputs;
            const QList<SoundDevice> &devices = devicesOf(m_state, change.target);
            const auto device = std::ranges::find(devices, change.id, &SoundDevice::id);
            if (const auto found = all.constFind(change.id); found != all.cend() && device != devices.end()) {
                if (mixes) {
                    const pa_cvolume volume =
                        mixed(*found, device->hasBalance ? std::optional(device->balance) : std::nullopt);
                    count((output ? pa_context_set_sink_volume_by_index : pa_context_set_source_volume_by_index)(
                        m_context, found->index, &volume, changeArrived, this));
                }
                if (change.muted) {
                    count((output ? pa_context_set_sink_mute_by_index : pa_context_set_source_mute_by_index)(
                        m_context, found->index, *change.muted, changeArrived, this));
                }
            }
        }
    }
    if (m_waiting > 0) {
        m_answer.start();
    } else {
        // It left in the meantime.
        m_sent.reset();
        sendNext();
    }
}

void SoundServer::changeArrived(pa_context *, int accepted, void *self)
{
    auto *server = static_cast<SoundServer *>(self);
    server->later([server, accepted] { server->arrived(accepted != 0); });
}

void SoundServer::arrived(bool accepted)
{
    if (!accepted) {
        qCWarning(lcSound) << "The sound server refused a change";
    }
    if (m_waiting > 0) {
        --m_waiting;
    }
    if (m_waiting > 0 || !m_sent) {
        return;
    }
    m_answer.stop();
    // The next one starts from what this one left, and not from an older reading.
    if (m_sent->volume || m_sent->balance) {
        const Hold hold(m_loop);
        read();
    }
    m_sent.reset();
    sendNext();
}

void SoundServer::use(Target target, const QString &id)
{
    if (!m_state.available || target == Target::Program) {
        return;
    }
    const Hold hold(m_loop);
    const QByteArray name = id.toUtf8();
    forget((target == Target::Output ? pa_context_set_default_sink
                                     : pa_context_set_default_source)(m_context, name.constData(), nullptr, nullptr));
}

void SoundServer::setMetering(bool metering)
{
    m_metering = metering;
    if (metering) {
        startMeter();
    } else {
        stopMeter();
        Q_EMIT levelChanged(0);
    }
}

void SoundServer::startMeter()
{
    if (!m_metering || !m_state.available || (m_meter && m_metered == m_known.output)) {
        return;
    }
    stopMeter();
    const Hold hold(m_loop);
    constexpr pa_sample_spec sample{.format = PA_SAMPLE_FLOAT32NE, .rate = peaksEachSecond, .channels = 1};
    const pa_buffer_attr buffer{.maxlength = static_cast<std::uint32_t>(-1),
                                .tlength = static_cast<std::uint32_t>(-1),
                                .prebuf = static_cast<std::uint32_t>(-1),
                                .minreq = static_cast<std::uint32_t>(-1),
                                .fragsize = sizeof(float)};
    m_meter = pa_stream_new(m_context, "Meter", &sample, nullptr);
    if (!m_meter) {
        return;
    }
    m_metered = m_known.output;
    pa_stream_set_read_callback(m_meter, readPeak, this);
    const QByteArray monitor = m_metered.toUtf8() + ".monitor";
    pa_stream_connect_record(
        m_meter, monitor.constData(), &buffer,
        static_cast<pa_stream_flags_t>(PA_STREAM_PEAK_DETECT | PA_STREAM_ADJUST_LATENCY | PA_STREAM_DONT_MOVE));
}

void SoundServer::stopMeter()
{
    if (m_meter) {
        const Hold hold(m_loop);
        pa_stream_set_read_callback(m_meter, nullptr, nullptr);
        pa_stream_disconnect(m_meter);
        pa_stream_unref(std::exchange(m_meter, nullptr));
        m_metered.clear();
    }
}

void SoundServer::readPeak(pa_stream *stream, std::size_t, void *self)
{
    auto *server = static_cast<SoundServer *>(self);
    float loudest = 0;
    while (pa_stream_readable_size(stream) > 0) {
        const void *data = nullptr;
        std::size_t size = 0;
        if (pa_stream_peek(stream, &data, &size) < 0 || size == 0) {
            break;
        }
        if (data) {
            for (std::size_t i = 0; i + sizeof(float) <= size; i += sizeof(float)) {
                float peak = 0;
                std::memcpy(&peak, static_cast<const char *>(data) + i, sizeof peak);
                loudest = std::max(loudest, std::abs(peak));
            }
        }
        pa_stream_drop(stream);
    }
    server->later([server, level = std::min(1.0, static_cast<double>(loudest))] {
        if (server->m_metering) {
            Q_EMIT server->levelChanged(level);
        }
    });
}

namespace
{
// What is left to play. It ends with its stream.
struct Playing {
    QByteArray samples;
    qsizetype written = 0;
};

void writeSamples(pa_stream *stream, std::size_t room, void *data)
{
    auto *playing = static_cast<Playing *>(data);
    const qsizetype size = std::min(static_cast<qsizetype>(room), playing->samples.size() - playing->written);
    if (size > 0) {
        pa_stream_write(stream, playing->samples.constData() + playing->written, static_cast<std::size_t>(size),
                        nullptr, 0, PA_SEEK_RELATIVE);
        playing->written += size;
    }
    if (playing->written == playing->samples.size()) {
        pa_stream_set_write_callback(stream, nullptr, nullptr);
        forget(pa_stream_drain(stream, [](pa_stream *ended, int, void *) { pa_stream_disconnect(ended); }, nullptr));
    }
}

void endPlaying(pa_stream *stream, void *data)
{
    const pa_stream_state_t state = pa_stream_get_state(stream);
    if (state == PA_STREAM_TERMINATED || state == PA_STREAM_FAILED) {
        pa_stream_set_state_callback(stream, nullptr, nullptr);
        pa_stream_set_write_callback(stream, nullptr, nullptr);
        delete static_cast<Playing *>(data);
        pa_stream_unref(stream);
    }
}
} // namespace

void SoundServer::play(const QByteArray &samples, int percent)
{
    if (!m_state.available || samples.isEmpty()) {
        return;
    }
    const Hold hold(m_loop);
    constexpr pa_sample_spec sample{.format = PA_SAMPLE_FLOAT32NE, .rate = samplesEachSecond, .channels = 1};
    pa_proplist *about = pa_proplist_new();
    pa_proplist_sets(about, PA_PROP_MEDIA_ROLE, "event");
    pa_proplist_sets(about, PA_PROP_APPLICATION_ID, "org.orla.Shell");
    // Its volume is the one asked here, and never one that the server remembers.
    pa_proplist_sets(about, "state.restore-props", "false");
    pa_stream *stream = pa_stream_new_with_proplist(m_context, "Sound", &sample, nullptr, about);
    pa_proplist_free(about);
    if (!stream) {
        return;
    }
    auto *playing = new Playing{samples};
    pa_stream_set_state_callback(stream, endPlaying, playing);
    pa_stream_set_write_callback(stream, writeSamples, playing);
    pa_cvolume volume;
    pa_cvolume_set(&volume, 1, volumeOf(percent));
    const pa_buffer_attr buffer{.maxlength = static_cast<std::uint32_t>(-1),
                                .tlength = static_cast<std::uint32_t>(pa_usec_to_bytes(40'000, &sample)),
                                .prebuf = 0,
                                .minreq = static_cast<std::uint32_t>(-1),
                                .fragsize = static_cast<std::uint32_t>(-1)};
    if (pa_stream_connect_playback(stream, nullptr, &buffer, PA_STREAM_ADJUST_LATENCY, &volume, nullptr) < 0 &&
        pa_stream_get_state(stream) == PA_STREAM_UNCONNECTED) {
        delete playing;
        pa_stream_unref(stream);
    }
}
} // namespace Orla
