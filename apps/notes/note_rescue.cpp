#include "note_rescue.h"

#include "file_texts.h"
#include "note_drafts.h"
#include "places.h"
#include "text_file.h"

#include <QDir>
#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace Orla
{
QString pathInDocuments(const QString &name)
{
    const QString documents = Places().folder(u"documents"_s).toLocalFile();
    const QDir folder(documents.isEmpty() ? QDir::homePath() : documents);
    return folder.filePath(freeName(name, false, [&folder](const QString &one) { return folder.exists(one); }));
}

QStringList NoteRescue::rescue()
{
    QStringList names;
    const NoteDrafts drafts;
    const QList<NoteDraft> lost = drafts.lost();
    for (const NoteDraft &draft : lost) {
        const QString path = pathInDocuments(QFileInfo(draft.path).fileName());
        if (writeTextFile(path, {.text = draft.text})) {
            drafts.drop(draft.path);
            names.append(QFileInfo(path).fileName());
        }
    }
    return names;
}
} // namespace Orla
