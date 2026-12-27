#include "app_host.h"
#include "notice_pictures.h"

#include <QQmlEngine>

// The notices of Orla, which the shell keeps.
int main(int argc, char **argv)
{
    const auto prepare = [](QQmlEngine &engine) {
        engine.addImageProvider(QStringLiteral("notice"), new Orla::NoticePictures);
    };
    return Orla::runApplication(argc, argv,
                                {.name = "Notices", .module = "Orla.NoticesApp", .usage = {}, .prepare = prepare});
}
