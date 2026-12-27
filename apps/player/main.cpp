#include "app_host.h"
#include "mpris.h"
#include "player.h"

#include <QCoreApplication>
#include <QQmlEngine>

// The media of Orla: the music and the videos of the person. With files, it plays them.
int main(int argc, char **argv)
{
    using Orla::AppHost;
    const auto prepare = [](QQmlEngine &engine) {
        auto *player = engine.singletonInstance<Orla::Player *>("Orla.PlayerApp", "Player");
        AppHost &host = AppHost::instance();
        // The music goes on without the window, and a video ends with it.
        QObject::connect(&host, &AppHost::frontChanged, player, [player, &host] {
            if (!host.front()) {
                player->windowClosed();
            }
        });
        QObject::connect(player, &Orla::Player::busyChanged, &host,
                         [player, &host] { host.setStays(player->isBusy()); });
        Orla::offerPlayer(*player,
                          {.raise = [&host] { host.request({}); },
                           .open = [&host](const QString &address) { host.request({address}); },
                           .quit = [] { QCoreApplication::quit(); }},
                          QDBusConnection::sessionBus(), player);
    };
    return Orla::runApplication(
        argc, argv,
        {.name = "Player", .module = "Orla.PlayerApp", .usage = "media", .opensFiles = true, .prepare = prepare});
}
