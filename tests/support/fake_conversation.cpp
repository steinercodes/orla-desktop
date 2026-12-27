// Takes the place of the conversation of polkit with PAM, in tests that load it before libpolkit-agent-1. No password
// of a test ever reaches this computer. What it does depends on the beginning of the cookie: see fake_permissions.py.
#define POLKIT_AGENT_I_KNOW_API_IS_SUBJECT_TO_CHANGE
#include <polkitagent/polkitagent.h>

#include <string_view>

namespace
{
constexpr std::string_view password = "orla-teste";
constexpr std::string_view code = "246810";
constexpr guint moment = 60; // Milliseconds.

struct Invented {
    GObject parent;
    PolkitIdentity *identity;
    char *cookie;
    int step;
    bool right;
    guint waiting;
};
struct InventedClass {
    GObjectClass parent;
};
GType invented_get_type();
G_DEFINE_TYPE(Invented, invented, G_TYPE_OBJECT)

bool begins(const Invented *self, std::string_view kind)
{
    return std::string_view(self->cookie).starts_with(kind);
}

// The one of the test, as in fake_system.py, and never the one of the computer.
GDBusConnection *busOfTheTest()
{
    const char *address = g_getenv("DBUS_SYSTEM_BUS_ADDRESS");
    if (!address || std::string_view(address).empty()) {
        address = g_getenv("DBUS_SESSION_BUS_ADDRESS");
    }
    return g_dbus_connection_new_for_address_sync(
        address,
        static_cast<GDBusConnectionFlags>(G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
                                          G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION),
        nullptr, nullptr, nullptr);
}

void complete(Invented *self, bool allowed)
{
    if (allowed) {
        // As the helper of polkit does, which is who polkit believes.
        g_autoptr(GDBusConnection) bus = busOfTheTest();
        GVariantBuilder details;
        g_variant_builder_init(&details, G_VARIANT_TYPE("a{sv}"));
        const auto uid = static_cast<guint>(polkit_unix_user_get_uid(POLKIT_UNIX_USER(self->identity)));
        g_variant_builder_add(&details, "{sv}", "uid", g_variant_new_uint32(uid));
        g_autoptr(GVariant) answer =
            g_dbus_connection_call_sync(bus, "org.freedesktop.PolicyKit1", "/org/freedesktop/PolicyKit1/Authority",
                                        "org.freedesktop.PolicyKit1.Authority", "AuthenticationAgentResponse2",
                                        g_variant_new("(us(sa{sv}))", uid, self->cookie, "unix-user", &details),
                                        nullptr, G_DBUS_CALL_FLAGS_NONE, 2000, nullptr, nullptr);
    }
    g_signal_emit_by_name(self, "completed", static_cast<gboolean>(allowed));
}

gboolean go(gpointer data)
{
    auto *self = static_cast<Invented *>(data);
    self->waiting = 0;
    g_object_ref(self);
    const int step = self->step++;
    if (begins(self, "broken")) {
        complete(self, false);
    } else if (begins(self, "open")) {
        complete(self, true);
    } else if (begins(self, "finger")) {
        if (step == 0) {
            g_signal_emit_by_name(self, "show-info", "Encoste o dedo no leitor");
            self->waiting = g_timeout_add(700, go, self);
        } else {
            complete(self, true);
        }
    } else if (step == 0) {
        if (begins(self, "locked")) {
            g_signal_emit_by_name(self, "show-error", "A conta espera 10 minutos depois de muitas senhas erradas");
        }
        g_signal_emit_by_name(self, "request", "Password: ", FALSE);
    } else if (step == 1 && self->right && begins(self, "code")) {
        g_signal_emit_by_name(self, "request", "Código do celular:", TRUE);
    } else {
        complete(self, self->right);
    }
    g_object_unref(self);
    return G_SOURCE_REMOVE;
}

void invented_init(Invented *self)
{
    self->right = true;
}

void invented_finalize(GObject *object)
{
    auto *self = reinterpret_cast<Invented *>(object);
    if (self->waiting) {
        g_source_remove(self->waiting);
    }
    g_free(self->cookie);
    g_object_unref(self->identity);
    G_OBJECT_CLASS(invented_parent_class)->finalize(object);
}

void invented_class_init(InventedClass *type)
{
    G_OBJECT_CLASS(type)->finalize = invented_finalize;
    const auto add = [type](const char *name, auto... arguments) {
        g_signal_new(name, G_TYPE_FROM_CLASS(type), G_SIGNAL_RUN_LAST, 0, nullptr, nullptr, nullptr, G_TYPE_NONE,
                     sizeof...(arguments), arguments...);
    };
    add("request", G_TYPE_STRING, G_TYPE_BOOLEAN);
    add("show-info", G_TYPE_STRING);
    add("show-error", G_TYPE_STRING);
    add("completed", G_TYPE_BOOLEAN);
}
} // namespace

extern "C" {
PolkitAgentSession *polkit_agent_session_new(PolkitIdentity *identity, const gchar *cookie)
{
    auto *self = static_cast<Invented *>(g_object_new(invented_get_type(), nullptr));
    self->identity = POLKIT_IDENTITY(g_object_ref(identity));
    self->cookie = g_strdup(cookie);
    return reinterpret_cast<PolkitAgentSession *>(self);
}

void polkit_agent_session_initiate(PolkitAgentSession *session)
{
    auto *self = reinterpret_cast<Invented *>(session);
    self->waiting = g_timeout_add(moment, go, self);
}

void polkit_agent_session_response(PolkitAgentSession *session, const gchar *response)
{
    auto *self = reinterpret_cast<Invented *>(session);
    self->right = self->right && response == (self->step == 1 ? password : code);
    self->waiting = g_timeout_add(self->right ? moment : 5 * moment, go, self);
}

void polkit_agent_session_cancel(PolkitAgentSession *session)
{
    auto *self = reinterpret_cast<Invented *>(session);
    if (self->waiting) {
        g_source_remove(self->waiting);
        self->waiting = 0;
    }
    g_signal_emit_by_name(self, "completed", FALSE);
}
}
