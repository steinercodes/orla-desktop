#include "decoder.h"

#include <QDir>
#include <QFile>
#include <QtEnvironmentVariables>

#include <dlfcn.h>
#include <link.h>

#include <string_view>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
QByteArray lineOf(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readLine().trimmed() : QByteArray();
}

void setWish(const char *name, const QByteArray &value)
{
    if (!qEnvironmentVariableIsSet(name)) {
        qputenv(name, value);
    }
}

// Of the headers of FFmpeg, which nothing else here needs.
constexpr int quiet = -8;

int silence(dl_phdr_info *library, std::size_t /*size*/, void * /*data*/)
{
    if (!std::string_view(library->dlpi_name).contains("/libavutil.so")) {
        return 0;
    }
    if (void *loaded = dlopen(library->dlpi_name, RTLD_LAZY | RTLD_NOLOAD)) {
        using SetLevel = void (*)(int);
        if (const auto setLevel = reinterpret_cast<SetLevel>(dlsym(loaded, "av_log_set_level"))) {
            setLevel(quiet);
        }
        dlclose(loaded);
    }
    return 1;
}
} // namespace

QByteArray decodingHelp(const QString &root)
{
    // The one of NVIDIA only when it also draws the screen: in a laptop with two cards, the other one spends less.
    const QDir cards(root + "/sys/class/drm"_L1);
    const QStringList names = cards.entryList({u"card*"_s}, QDir::Dirs);
    for (const QString &name : names) {
        const QString device = cards.filePath(name) + "/device/"_L1;
        if (lineOf(device + "boot_vga"_L1) == "1" && lineOf(device + "vendor"_L1) == "0x10de" &&
            QFile::exists(root + "/proc/driver/nvidia/version"_L1)) {
            return "cuda"_ba;
        }
    }
    return "vaapi"_ba;
}

void prepareDecoder()
{
    setWish("QT_FFMPEG_PROTOCOL_WHITELIST", "file"_ba);
    setWish("QT_FFMPEG_DECODING_HW_DEVICE_TYPES", decodingHelp({}));
    // Nothing is recorded here.
    setWish("QT_FFMPEG_ENCODING_HW_DEVICE_TYPES", ","_ba);
}

void silenceDecoder()
{
    dl_iterate_phdr(silence, nullptr);
}
} // namespace Orla
