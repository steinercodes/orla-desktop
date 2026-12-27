#pragma once

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

// A person with nothing but the folders that everybody has. Made before the application, because Qt and KIO read where
// the home is only once.
class OwnHome
{
public:
    OwnHome()
    {
        using namespace Qt::StringLiterals;
        const auto set = [this](const char *name, const QString &folder) {
            QDir().mkpath(path(folder));
            qputenv(name, QFile::encodeName(path(folder)));
        };
        set("HOME", u"home"_s);
        set("XDG_CACHE_HOME", u"home/.cache"_s);
        set("XDG_CONFIG_HOME", u"home/.config"_s);
        set("XDG_DATA_HOME", u"home/.local/share"_s);
        set("XDG_STATE_HOME", u"home/.local/state"_s);
        set("XDG_RUNTIME_DIR", u"runtime"_s);
        QFile::setPermissions(path(u"runtime"_s), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        // The types of files are the ones of the computer. Its applications are not here.
        set("XDG_DATA_DIRS", u"system"_s);
        QFile::link(u"/usr/share/mime"_s, path(u"system/mime"_s));
        qputenv("XDG_CURRENT_DESKTOP", "OrlaDev");
        QByteArray lines;
        for (const auto &[name, folder] :
             {std::pair("DESKTOP", "Área de trabalho"), std::pair("DOCUMENTS", "Documentos"),
              std::pair("DOWNLOAD", "Downloads"), std::pair("PICTURES", "Imagens"), std::pair("VIDEOS", "Vídeos"),
              std::pair("MUSIC", "Música")}) {
            lines += QByteArray("XDG_") + name + "_DIR=\"$HOME/" + folder + "\"\n";
            QDir().mkpath(path(u"home/"_s + QString::fromUtf8(folder)));
        }
        write(u"home/.config/user-dirs.dirs"_s, lines);
    }

    [[nodiscard]] QString path(const QString &name) const
    {
        return m_folder.filePath(name);
    }
    [[nodiscard]] QUrl url(const QString &name) const
    {
        return QUrl::fromLocalFile(path(name));
    }
    void write(const QString &name, const QByteArray &content = "x") const
    {
        const QString file = path(name);
        QDir().mkpath(QFileInfo(file).path());
        QFile output(file);
        if (!output.open(QIODevice::WriteOnly) || output.write(content) != content.size()) {
            qFatal("%s was not written", qPrintable(file));
        }
    }
    [[nodiscard]] QByteArray read(const QString &name) const
    {
        QFile file(path(name));
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("(missing)");
    }
    [[nodiscard]] bool has(const QString &name) const
    {
        const QFileInfo info(path(name));
        return info.exists() || info.isSymLink();
    }
    // The names of what is in a folder, also of what is hidden.
    [[nodiscard]] QStringList names(const QString &folder) const
    {
        return QDir(path(folder)).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
    }

private:
    QTemporaryDir m_folder;
};
