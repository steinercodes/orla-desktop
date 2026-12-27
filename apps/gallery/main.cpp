#include "app_host.h"
#include "thumbnails.h"

#include <QQmlEngine>

#include <malloc.h>

// The gallery of Orla. Without an argument it shows the albums, with a picture also the others of its folder, and with
// many of them only those.
int main(int argc, char **argv)
{
    // A photograph takes tens of megabytes while it is read. Fixed, or the library would keep them for the next one
    // (specs/0033-gallery.md).
    mallopt(M_MMAP_THRESHOLD, 1024 * 1024);
    const auto prepare = [](QQmlEngine &engine) {
        engine.addImageProvider(QStringLiteral("thumbnail"), new Orla::ThumbnailProvider);
        engine.addImageProvider(QStringLiteral("picture"), new Orla::PictureProvider);
    };
    return Orla::runApplication(
        argc, argv,
        {.name = "Gallery", .module = "Orla.GalleryApp", .usage = "picture", .opensFiles = true, .prepare = prepare});
}
