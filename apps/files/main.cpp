#include "app_host.h"
#include "thumbnails.h"

#include <QQmlEngine>

// The files of Orla. The argument is a folder to show, or a file to show in its folder. With "--select", all of them
// are shown in their folders, and with "--properties", also what is known about them.
int main(int argc, char **argv)
{
    const auto prepare = [](QQmlEngine &engine) {
        engine.addImageProvider(QStringLiteral("thumbnail"), new Orla::ThumbnailProvider);
    };
    return Orla::runApplication(argc, argv,
                                {.name = "Files",
                                 .module = "Orla.FilesApp",
                                 .usage = "folder",
                                 .opensFiles = true,
                                 .hasManyWindows = true,
                                 .purposes = {QStringLiteral("select"), QStringLiteral("properties")},
                                 .prepare = prepare});
}
