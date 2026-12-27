#include "file_clipboard.h"

#include <KUrlMimeData>

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMimeData>

#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto kdeType = "application/x-kde-cutselection"_L1;
constexpr auto gnomeType = "x-special/gnome-copied-files"_L1;
} // namespace

FileClipboard::FileClipboard(QObject *parent) : QObject(parent)
{
    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this, &FileClipboard::read);
    read();
}

std::unique_ptr<QMimeData> FileClipboard::dataFor(const QList<QUrl> &files, bool cut)
{
    auto data = std::make_unique<QMimeData>();
    data->setUrls(files);
    QStringList paths;
    QByteArray lines = cut ? "cut" : "copy";
    for (const QUrl &file : files) {
        paths.append(file.isLocalFile() ? file.toLocalFile() : file.toString());
        lines += '\n' + file.toEncoded();
    }
    data->setText(paths.join(u'\n'));
    data->setData(gnomeType, lines);
    data->setData(kdeType, cut ? "1" : "0");
    // An isolated application gets them through the portal of documents.
    KUrlMimeData::exportUrlsToPortal(data.get());
    return data;
}

bool FileClipboard::isCut(const QMimeData &data)
{
    return data.data(kdeType).startsWith('1') || data.data(gnomeType).startsWith("cut\n");
}

QList<QUrl> FileClipboard::filesIn(const QString &lines)
{
    QList<QUrl> files;
    const QStringList all = lines.split(u'\n', Qt::SkipEmptyParts);
    for (qsizetype i = 1; i < all.size(); ++i) {
        const QUrl file = QUrl::fromEncoded(all[i].trimmed().toUtf8(), QUrl::StrictMode);
        const QFileInfo info(file.toLocalFile());
        if (!file.isValid() || (file.isLocalFile() && !info.exists() && !info.isSymLink())) {
            return {};
        }
        files.append(file);
    }
    return files;
}

void FileClipboard::copy(const QList<QUrl> &files)
{
    if (!files.isEmpty()) {
        QGuiApplication::clipboard()->setMimeData(dataFor(files, false).release());
    }
}

void FileClipboard::cutOut(const QList<QUrl> &files)
{
    if (!files.isEmpty()) {
        QGuiApplication::clipboard()->setMimeData(dataFor(files, true).release());
    }
}

void FileClipboard::clear()
{
    QGuiApplication::clipboard()->clear();
}

void FileClipboard::read()
{
    const QMimeData *data = QGuiApplication::clipboard()->mimeData();
    QList<QUrl> files;
    if (data && data->hasUrls()) {
        files = filesIn(QString::fromUtf8(data->data(gnomeType)));
        if (files.isEmpty()) {
            files = KUrlMimeData::urlsFromMimeData(data);
        }
        files.removeIf([](const QUrl &url) { return !url.isLocalFile() && url.scheme() != "trash"_L1; });
    }
    const bool cut = data && !files.isEmpty() && isCut(*data);
    if (files != m_files || cut != m_isCut) {
        m_files = std::move(files);
        m_isCut = cut;
        Q_EMIT changed();
    }
}
} // namespace Orla
