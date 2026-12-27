// orla-sound-filter: the equalizer and the mono sound of Orla, as a filter that the sound server puts before the output
// in use. The filter itself is the module of PipeWire. This program loads it, and changes it while it plays.
//
// Each line of the standard input has the five gains, in decibels, and 0 or 1 for the mono sound. It ends with the
// input, so that it never outlives the shell.

#include <pipewire/impl.h>
#include <pipewire/pipewire.h>
#include <spa/param/props.h>
#include <spa/pod/builder.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdio>
#include <exception>
#include <format>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>

#include <unistd.h>

namespace
{
constexpr std::size_t bandCount = 5;
constexpr double mostGain = 12;
// As in design/orla-media.js. A shelf there has no width of its own, which is the same as this one.
constexpr std::array<double, bandCount> frequencies{60, 230, 910, 3600, 14000};
constexpr double peakWidth = 0.9;
constexpr double shelfWidth = 0.7071;
constexpr std::array sides{'l', 'r'};

struct Values {
    std::array<double, bandCount> gains{};
    bool mono = false;
};

std::optional<Values> parse(const std::string &line)
{
    std::istringstream text(line);
    text.imbue(std::locale::classic());
    Values values;
    for (double &gain : values.gains) {
        if (!(text >> gain) || gain < -mostGain || gain > mostGain) {
            return std::nullopt;
        }
    }
    int mono = 0;
    if (!(text >> mono)) {
        return std::nullopt;
    }
    values.mono = mono != 0;
    return values;
}

std::string bandName(char side, std::size_t band)
{
    return std::format("{}{}", side, band + 1);
}

// How much of each side there is in this one.
double share(char side, char from, bool mono)
{
    return mono ? 0.5 : side == from ? 1 : 0;
}

// Both sides go to one mixer for each side, and from there through the five bands.
std::string graph(const Values &values)
{
    std::string nodes;
    std::string links;
    for (const char side : sides) {
        nodes += std::format("{{ type = builtin label = copy name = {}in }}\n", side);
        nodes +=
            std::format("{{ type = builtin label = mixer name = {}mix control = {{ \"Gain 1\" = {:.2f} \"Gain 2\" = "
                        "{:.2f} }} }}\n",
                        side, share(side, 'l', values.mono), share(side, 'r', values.mono));
        for (const char to : sides) {
            links +=
                std::format("{{ output = \"{}in:Out\" input = \"{}mix:In {}\" }}\n", side, to, side == 'l' ? 1 : 2);
        }
        std::string before = std::format("{}mix", side);
        for (std::size_t band = 0; band < bandCount; ++band) {
            const bool shelf = band == 0 || band == bandCount - 1;
            const char *label = band == 0 ? "bq_lowshelf" : shelf ? "bq_highshelf" : "bq_peaking";
            nodes += std::format(
                "{{ type = builtin label = {} name = {} control = {{ Freq = {:.1f} Q = {:.4f} Gain = {:.2f} "
                "}} }}\n",
                label, bandName(side, band), frequencies[band], shelf ? shelfWidth : peakWidth, values.gains[band]);
            links += std::format("{{ output = \"{}:Out\" input = \"{}:In\" }}\n", before, bandName(side, band));
            before = bandName(side, band);
        }
    }
    return std::format(
        "nodes = [ {} ] links = [ {} ] inputs = [ \"lin:In\" \"rin:In\" ] outputs = [ \"l{}:Out\" \"r{}:Out\" ]", nodes,
        links, bandCount, bandCount);
}

class Filter
{
public:
    Filter() : m_name(std::format("orla.equalizer.{}", getpid())) {}

    int run()
    {
        m_loop = pw_main_loop_new(nullptr);
        if (!m_loop) {
            return fail("no loop");
        }
        spa_source *input = pw_loop_add_io(pw_main_loop_get_loop(m_loop), STDIN_FILENO,
                                           SPA_IO_IN | SPA_IO_HUP | SPA_IO_ERR, false, readInput, this);
        for (const int signal : {SIGINT, SIGTERM}) {
            pw_loop_add_signal(
                pw_main_loop_get_loop(m_loop), signal, [](void *self, int) { static_cast<Filter *>(self)->quit(0); },
                this);
        }
        if (input) {
            pw_main_loop_run(m_loop);
        }
        return m_result;
    }

    ~Filter()
    {
        if (m_node) {
            pw_proxy_destroy(m_node);
        }
        if (m_registry) {
            pw_proxy_destroy(reinterpret_cast<pw_proxy *>(m_registry));
        }
        if (m_context) {
            pw_context_destroy(m_context);
        }
        if (m_loop) {
            pw_main_loop_destroy(m_loop);
        }
    }
    Filter(const Filter &) = delete;
    Filter &operator=(const Filter &) = delete;

private:
    static int fail(const char *reason)
    {
        std::fprintf(stderr, "orla-sound-filter: %s\n", reason);
        return 1;
    }
    void quit(int result)
    {
        m_result = result;
        pw_main_loop_quit(m_loop);
    }

    static void readInput(void *data, int descriptor, std::uint32_t)
    {
        auto *self = static_cast<Filter *>(data);
        std::array<char, 256> buffer{};
        const ssize_t size = read(descriptor, buffer.data(), buffer.size());
        if (size == 0 || (size < 0 && errno != EINTR && errno != EAGAIN)) {
            self->quit(0);
            return;
        }
        self->m_text.append(buffer.data(), static_cast<std::size_t>(std::max<ssize_t>(size, 0)));
        // Only the last one that has a meaning counts.
        std::optional<Values> values;
        for (std::size_t end = 0; (end = self->m_text.find('\n')) != std::string::npos;) {
            if (const std::optional<Values> line = parse(self->m_text.substr(0, end))) {
                values = line;
            }
            self->m_text.erase(0, end + 1);
        }
        if (values) {
            self->use(*values);
        }
    }

    void use(const Values &values)
    {
        m_values = values;
        if (!m_context && !start()) {
            quit(1);
            return;
        }
        send();
    }

    bool start()
    {
        m_context = pw_context_new(pw_main_loop_get_loop(m_loop), nullptr, 0);
        pw_core *core = m_context ? pw_context_connect(m_context, nullptr, 0) : nullptr;
        if (!core) {
            fail("no sound server");
            return false;
        }
        static constexpr pw_core_events coreEvents = [] {
            pw_core_events events{};
            events.version = PW_VERSION_CORE_EVENTS;
            events.error = [](void *self, std::uint32_t id, int, int result, const char *) {
                if (id == PW_ID_CORE && result == -EPIPE) {
                    static_cast<Filter *>(self)->quit(1);
                }
            };
            return events;
        }();
        pw_core_add_listener(core, &m_coreHook, &coreEvents, this);
        static constexpr pw_registry_events registryEvents = [] {
            pw_registry_events events{};
            events.version = PW_VERSION_REGISTRY_EVENTS;
            events.global = found;
            return events;
        }();
        m_registry = pw_core_get_registry(core, PW_VERSION_REGISTRY, 0);
        pw_registry_add_listener(m_registry, &m_registryHook, &registryEvents, this);
        const std::string arguments = std::format(
            "{{ node.description = \"Orla\" media.name = \"Orla\" filter.graph = {{ {} }} audio.channels = 2 "
            "audio.position = [ FL "
            "FR ] capture.props = {{ node.name = {} media.class = Audio/Sink filter.smart = true filter.smart.name = "
            "orla-equalizer }} playback.props = {{ node.name = {}.output node.passive = true application.id = "
            "org.orla.Shell }} }}",
            graph(m_values), m_name, m_name);
        if (!pw_context_load_module(m_context, "libpipewire-module-filter-chain", arguments.c_str(), nullptr)) {
            fail("the filter was not loaded");
            return false;
        }
        return true;
    }

    static void found(void *data, std::uint32_t id, std::uint32_t, const char *type, std::uint32_t,
                      const spa_dict *properties)
    {
        auto *self = static_cast<Filter *>(data);
        const char *name = properties ? spa_dict_lookup(properties, PW_KEY_NODE_NAME) : nullptr;
        if (self->m_node || std::string_view(type) != PW_TYPE_INTERFACE_Node || !name || self->m_name != name) {
            return;
        }
        self->m_node =
            static_cast<pw_proxy *>(pw_registry_bind(self->m_registry, id, PW_TYPE_INTERFACE_Node, PW_VERSION_NODE, 0));
        // The values may have changed since the filter was loaded.
        self->send();
    }

    void send()
    {
        if (!m_node) {
            return;
        }
        std::array<std::uint8_t, 4096> buffer{};
        spa_pod_builder builder = SPA_POD_BUILDER_INIT(buffer.data(), buffer.size());
        std::array<spa_pod_frame, 2> frames{};
        spa_pod_builder_push_object(&builder, frames.data(), SPA_TYPE_OBJECT_Props, SPA_PARAM_Props);
        spa_pod_builder_prop(&builder, SPA_PROP_params, 0);
        spa_pod_builder_push_struct(&builder, &frames[1]);
        const auto add = [&builder](const std::string &name, double value) {
            spa_pod_builder_string(&builder, name.c_str());
            spa_pod_builder_float(&builder, static_cast<float>(value));
        };
        for (const char side : sides) {
            add(std::format("{}mix:Gain 1", side), share(side, 'l', m_values.mono));
            add(std::format("{}mix:Gain 2", side), share(side, 'r', m_values.mono));
            for (std::size_t band = 0; band < bandCount; ++band) {
                add(std::format("{}:Gain", bandName(side, band)), m_values.gains[band]);
            }
        }
        spa_pod_builder_pop(&builder, &frames[1]);
        const auto *properties = static_cast<spa_pod *>(spa_pod_builder_pop(&builder, frames.data()));
        pw_node_set_param(reinterpret_cast<pw_node *>(m_node), SPA_PARAM_Props, 0, properties);
    }

    std::string m_name;
    std::string m_text;
    Values m_values;
    int m_result = 0;
    pw_main_loop *m_loop = nullptr;
    pw_context *m_context = nullptr;
    pw_registry *m_registry = nullptr;
    pw_proxy *m_node = nullptr;
    spa_hook m_coreHook{};
    spa_hook m_registryHook{};
};
} // namespace

int main(int argc, char **argv)
{
    pw_init(&argc, &argv);
    int result = 1;
    try {
        Filter filter;
        result = filter.run();
    } catch (const std::exception &error) {
        std::fprintf(stderr, "orla-sound-filter: %s\n", error.what());
    }
    pw_deinit();
    return result;
}
