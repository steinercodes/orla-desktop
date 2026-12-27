#include "file_choice.h"

#include "file_texts.h"
#include "places.h"

#include <QFileInfo>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
void FileChoice::setRequest(const FileRequest &request)
{
    if (request == m_request) {
        return;
    }
    m_request = request;
    const int last = static_cast<int>(request.filters.size()) - 1;
    m_request.filter = std::clamp(request.filter, 0, std::max(0, last));
    m_name = cleanFileName(request.name);
    m_isOver = false;
    Q_EMIT requestChanged();
    Q_EMIT optionsChanged();
    Q_EMIT filterChanged();
    Q_EMIT changed();
}

QStringList FileChoice::filterNames() const
{
    QStringList names;
    for (const FileFilter &filter : m_request.filters) {
        names.append(filter.text());
    }
    return names;
}

void FileChoice::setFilterIndex(int index)
{
    if (index != m_request.filter && index >= 0 && index < m_request.filters.size()) {
        m_request.filter = index;
        Q_EMIT filterChanged();
    }
}

void FileChoice::setOption(int index, const QString &value)
{
    if (index < 0 || index >= m_request.options.size()) {
        return;
    }
    FileOption &option = m_request.options[index];
    const bool isKnown =
        option.values.isEmpty() ? value == "true"_L1 || value == "false"_L1 : option.values.contains(value);
    if (isKnown && value != option.value) {
        option.value = value;
        Q_EMIT optionsChanged();
    }
}

void FileChoice::setFolder(const QUrl &folder)
{
    if (folder != m_folder) {
        m_folder = folder;
        Q_EMIT changed();
    }
}

void FileChoice::setSelection(const QList<FileEntry> &selection)
{
    if (selection == m_selection) {
        return;
    }
    m_selection = selection;
    // The one that is there is how a person says "this name".
    if (m_request.kind == "save"_L1 && selection.size() == 1 && !selection.constFirst().isFolder()) {
        m_name = selection.constFirst().name;
    }
    Q_EMIT changed();
}

void FileChoice::setName(const QString &name)
{
    if (name != m_name) {
        m_name = name;
        Q_EMIT changed();
    }
}

bool FileChoice::saves() const
{
    return m_request.kind == "save"_L1 || m_request.kind == "saveIn"_L1;
}

bool FileChoice::isPlace(const QUrl &folder) const // NOLINT(readability-convert-member-functions-to-static)
{
    return folder.isLocalFile() && !Places::isInTrash(folder);
}

bool FileChoice::isClosed() const
{
    return saves() && isPlace(m_folder) && !QFileInfo(m_folder.toLocalFile()).isWritable();
}

bool FileChoice::enters() const
{
    return m_request.kind != "folder"_L1 && m_selection.size() == 1 && m_selection.constFirst().isFolder();
}

bool FileChoice::isReady() const
{
    if (m_isOver) {
        return false;
    }
    if (enters()) {
        return true;
    }
    if (m_request.kind == "folder"_L1) {
        return m_selection.isEmpty() ? isPlace(m_folder) : std::ranges::all_of(m_selection, &FileEntry::isFolder);
    }
    if (m_request.kind == "file"_L1) {
        return !m_selection.isEmpty() && std::ranges::none_of(m_selection, [](const FileEntry &one) {
            return one.isFolder() || one.broken || !one.url.isLocalFile();
        });
    }
    if (m_request.kind == "save"_L1) {
        return isPlace(m_folder) && !isClosed() && !cleanFileName(m_name).isEmpty();
    }
    return isPlace(m_folder) && !isClosed();
}

QUrl FileChoice::inFolder(const QString &name) const
{
    QUrl url = m_folder.adjusted(QUrl::StripTrailingSlash);
    url.setPath(url.path() + u'/' + name);
    return url;
}

void FileChoice::accept()
{
    if (!isReady()) {
        return;
    }
    if (enters()) {
        Q_EMIT entered(m_selection.constFirst().url);
        return;
    }
    if (m_request.kind == "save"_L1) {
        const QString name = cleanFileName(m_name);
        const QUrl target = inFolder(name);
        const QFileInfo there(target.toLocalFile());
        if (there.isDir()) {
            m_name = cleanFileName(m_request.name);
            Q_EMIT changed();
            Q_EMIT entered(target);
        } else if (there.exists() || there.isSymLink()) {
            Q_EMIT replacing(name);
        } else {
            finish({target});
        }
        return;
    }
    if (m_request.kind == "saveIn"_L1) {
        QList<QUrl> files;
        QSet<QString> taken;
        for (const QString &wanted : std::as_const(m_request.names)) {
            const QString clean = cleanFileName(wanted);
            const QString name = freeName(clean.isEmpty() ? tr("File") : clean, false, [&](const QString &one) {
                const QFileInfo there(inFolder(one).toLocalFile());
                return taken.contains(one) || there.exists() || there.isSymLink();
            });
            taken.insert(name);
            files.append(inFolder(name));
        }
        finish(files);
        return;
    }
    QList<QUrl> files;
    for (const FileEntry &entry : std::as_const(m_selection)) {
        files.append(entry.url);
    }
    if (files.isEmpty()) {
        files.append(m_folder);
    }
    finish(m_request.several ? files : files.first(1));
}

void FileChoice::replace()
{
    if (m_request.kind == "save"_L1 && isReady()) {
        finish({inFolder(cleanFileName(m_name))});
    }
}

void FileChoice::finish(const QList<QUrl> &files)
{
    m_isOver = true;
    Q_EMIT changed();
    Q_EMIT chosen(files);
}

void FileChoice::cancel()
{
    if (!m_isOver) {
        m_isOver = true;
        Q_EMIT changed();
        Q_EMIT canceled();
    }
}
} // namespace Orla
