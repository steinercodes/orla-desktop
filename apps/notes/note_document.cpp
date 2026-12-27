#include "note_document.h"

#include "file_texts.h"
#include "note_rescue.h"

#include <QCryptographicHash>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QQuickItem>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QtConcurrentRun>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
// Of design/Notas.dc.html, and what a person who never stops writing may lose.
constexpr auto pause = 600ms;
constexpr auto longestPause = 5s;
// The bursts of the discs, and the programs that take the old file away before they put the new one there.
constexpr auto lookingPause = 200ms;
// A text that is counted at once, and not when the person stops for a moment.
constexpr int shortText = 50'000;
constexpr auto countingPause = 250ms;

QByteArray sumOf(const QByteArray &bytes)
{
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256);
}

// As the document has it. Its own toPlainText() makes other spaces of some of them.
QString plainText(const QTextDocument &document)
{
    QString text = document.toRawText();
    text.replace(QChar::ParagraphSeparator, u'\n');
    return onlyText(text);
}

QString reasonFor(TextProblem problem)
{
    switch (problem) {
    case TextProblem::Missing:
        return NoteDocument::tr("This file is not there anymore.");
    case TextProblem::Forbidden:
        return NoteDocument::tr("You do not have permission for this file.");
    case TextProblem::NotAFile:
        return NoteDocument::tr("This is not a file.");
    case TextProblem::TooLarge:
        return NoteDocument::tr("It is larger than %1, the most that fits here.").arg(FileTexts::size(mostText));
    case TextProblem::NotText:
        return NoteDocument::tr("What is in this file is not a text.");
    case TextProblem::Unreadable:
        return NoteDocument::tr("The disc could not be read.");
    case TextProblem::Full:
        return NoteDocument::tr("There is not enough space on this disc.");
    case TextProblem::Unwritable:
        return NoteDocument::tr("The disc could not be written.");
    }
    return {};
}
} // namespace

NoteDocument::NoteDocument(QObject *parent) : QObject(parent)
{
    m_pause.setSingleShot(true);
    m_longest.setSingleShot(true);
    m_counting.setSingleShot(true);
    m_looking.setSingleShot(true);
    connect(&m_pause, &QTimer::timeout, this, &NoteDocument::save);
    connect(&m_longest, &QTimer::timeout, this, &NoteDocument::save);
    connect(&m_counting, &QTimer::timeout, this, &NoteDocument::count);
    connect(&m_looking, &QTimer::timeout, this, &NoteDocument::look);
    const auto lookSoon = [this] { m_looking.start(lookingPause); };
    connect(&m_watch, &KDirWatch::dirty, this, lookSoon);
    connect(&m_watch, &KDirWatch::created, this, lookSoon);
    connect(&m_watch, &KDirWatch::deleted, this, lookSoon);
}

NoteDocument::~NoteDocument()
{
    m_writing.waitForFinished();
}

QQuickTextDocument *NoteDocument::editor() const
{
    return m_editor;
}

void NoteDocument::setEditor(QQuickTextDocument *editor)
{
    if (editor != m_editor) {
        m_editor = editor;
        setText(editor ? editor->textDocument() : nullptr);
        // Qt only does this for a text that comes through its own property: to draw the part that is seen, and not all
        // of it at every blink of the cursor.
        if (auto *item = editor ? qobject_cast<QQuickItem *>(editor->parent()) : nullptr) {
            item->setFlag(QQuickItem::ItemObservesViewport);
        }
        Q_EMIT editorChanged();
    }
}

void NoteDocument::setText(QTextDocument *text)
{
    if (m_text) {
        disconnect(m_text, nullptr, this, nullptr);
    }
    m_text = text;
    if (m_text) {
        // Without a layout, a document does not say that it changed.
        (void)m_text->documentLayout();
        connect(m_text, &QTextDocument::contentsChange, this, [this](int from, int, int added) {
            if (!m_isPutting) {
                noticeChange();
                keepSpacing(from, from + added);
            }
        });
        connect(m_text, &QTextDocument::modificationChanged, this, &NoteDocument::savedChanged);
    }
}

QString NoteDocument::name() const
{
    return QFileInfo(m_path).fileName();
}

bool NoteDocument::isSaved() const
{
    return !m_text || !m_text->isModified();
}

TextFile NoteDocument::current() const
{
    TextFile file = m_file;
    file.text = plainText(*m_text);
    return file;
}

void NoteDocument::keepSpacing(int from, int to)
{
    const auto isSpaced = [this](int first, int last) {
        for (QTextBlock block = m_text->findBlock(first); block.isValid() && block.position() <= last;
             block = block.next()) {
            if (block.blockFormat().lineHeightType() != QTextBlockFormat::ProportionalHeight) {
                return false;
            }
        }
        return true;
    };
    if (isSpaced(from, to)) {
        return;
    }
    // A document cannot be changed while it tells what changed.
    const bool isAsked = !m_unspaced.isNull();
    const int first = isAsked ? std::min(from, m_unspaced.selectionStart()) : from;
    const int last = std::min(isAsked ? std::max(to, m_unspaced.selectionEnd()) : to, m_text->characterCount() - 1);
    m_unspaced = QTextCursor(m_text);
    m_unspaced.setPosition(first);
    m_unspaced.setPosition(last, QTextCursor::KeepAnchor);
    if (!isAsked) {
        QMetaObject::invokeMethod(
            this,
            [this, isSpaced] {
                QTextCursor cursor = std::exchange(m_unspaced, QTextCursor());
                // Someone may have undone it already, and then there would be nothing to do again.
                if (m_text && cursor.document() == m_text &&
                    !isSpaced(cursor.selectionStart(), cursor.selectionEnd())) {
                    // Undoing takes both away.
                    cursor.joinPreviousEditBlock();
                    cursor.setBlockFormat(spacing());
                    cursor.endEditBlock();
                }
            },
            Qt::QueuedConnection);
    }
}

QTextBlockFormat NoteDocument::spacing() const
{
    QTextBlockFormat format;
    format.setLineHeight(m_lineHeight, QTextBlockFormat::ProportionalHeight);
    return format;
}

void NoteDocument::noticeChange()
{
    m_pause.start(pause);
    if (!m_longest.isActive()) {
        m_longest.start(longestPause);
    }
    m_isStale = true;
    const bool isShort = m_text->characterCount() < shortText;
    if (isShort || !m_counting.isActive()) {
        m_counting.start(isShort ? 0ms : countingPause);
    }
    findPlace();
}

void NoteDocument::setState(State state)
{
    m_state = state;
    Q_EMIT stateChanged();
}

void NoteDocument::setTrouble(Trouble trouble, const QString &reason)
{
    m_trouble = trouble;
    m_reason = reason;
    Q_EMIT troubleChanged();
}

void NoteDocument::setPath(const QString &path)
{
    if (path == m_path) {
        return;
    }
    if (!m_path.isEmpty()) {
        m_watch.removeFile(m_path);
    }
    m_path = path;
    if (!m_path.isEmpty()) {
        m_watch.addFile(m_path);
    }
    Q_EMIT fileChanged();
}

NoteDocument::Trouble NoteDocument::ownTrouble() const
{
    if (m_draft) {
        return Drafted;
    }
    if (m_file.isForeign) {
        return Foreign;
    }
    return m_file.isWritable ? NoTrouble : ReadOnly;
}

bool NoteDocument::open(const QUrl &file)
{
    if (!settle()) {
        return false;
    }
    begin(file.toLocalFile());
    return true;
}

void NoteDocument::forget()
{
    m_isWriting = false;
    // One that nobody decided about is not of what the person wrote now. If its file is gone, NoteRescue finds it.
    if (!m_path.isEmpty() && !m_draft) {
        m_drafts.drop(m_path);
    }
    begin({});
}

void NoteDocument::begin(const QString &path)
{
    ++m_round;
    stopReading();
    m_pause.stop();
    m_longest.stop();
    m_looking.stop();
    m_file = {};
    m_sum.clear();
    m_draft.reset();
    m_hasKept = false;
    setPath(path);
    setTrouble(NoTrouble);
    put({});
    setState(path.isEmpty() ? Empty : Loading);
    if (!path.isEmpty()) {
        read();
    }
}

void NoteDocument::read()
{
    m_isReading = true;
    QtConcurrent::run(readTextFile, m_path).then(this, [this, reading = ++m_reading](const Reading &result) {
        if (reading == m_reading) {
            m_isReading = false;
            finishReading(result);
        }
    });
}

void NoteDocument::stopReading()
{
    m_isReading = false;
    ++m_reading;
}

// Of a file that is being opened, or that another program changed.
void NoteDocument::finishReading(const Reading &reading)
{
    const bool isSame = m_state == Open;
    if (isSame && !isSaved()) {
        if (reading && sumOf(bytesOf(*reading)) == m_sum) {
            m_file.stamp = reading->stamp;
            if (m_trouble == Gone) {
                isBack();
            }
        } else {
            setTrouble(Conflict);
            (void)keepApart();
        }
        return;
    }
    if (!reading) {
        put({});
        setState(Refused);
        setTrouble(NoTrouble, reasonFor(reading.error()));
        return;
    }
    const QByteArray sum = sumOf(bytesOf(*reading));
    const bool isNew = !isSame || sum != m_sum || reading->isForeign;
    m_file = *reading;
    m_file.text.clear();
    m_sum = sum;
    // The editor takes it to the end.
    const int cursor = isSame ? static_cast<int>(std::min(qsizetype{m_cursor}, reading->text.size())) : 0;
    if (isNew) {
        Q_EMIT aboutToShow();
        put(reading->text);
    }
    if (!isSame) {
        m_draft = m_drafts.find(m_path);
        if (m_draft && m_draft->text == reading->text) {
            m_drafts.drop(m_path);
            m_draft.reset();
        }
    }
    setState(Open);
    setTrouble(ownTrouble());
    if (isNew) {
        Q_EMIT shown(isSame, cursor);
    }
}

void NoteDocument::put(const QString &text)
{
    if (m_text) {
        m_isPutting = true;
        // Nothing of another document can be undone here.
        m_text->setUndoRedoEnabled(false);
        QTextCursor cursor(m_text);
        cursor.beginEditBlock();
        cursor.select(QTextCursor::Document);
        cursor.removeSelectedText();
        cursor.setBlockFormat(spacing());
        cursor.insertText(text);
        cursor.endEditBlock();
        m_text->setUndoRedoEnabled(true);
        m_text->setModified(false);
        m_isPutting = false;
    }
    m_isStale = true;
    count();
    findPlace();
}

NoteDocument::Outcome NoteDocument::write(const QString &path, const TextFile &file, const FileStamp &stamp,
                                          const QByteArray &sum)
{
    const FileStamp now = FileStamp::of(path);
    if (!now.exists()) {
        return std::unexpected(Failure{Refusal::Gone});
    }
    if (now != stamp) {
        // Some programs only touch it.
        QFile other(path);
        if (!other.open(QIODevice::ReadOnly) || sumOf(other.read(mostText + 1)) != sum) {
            return std::unexpected(Failure{Refusal::Changed});
        }
    }
    const auto written = writeTextFile(path, file);
    if (!written) {
        return std::unexpected(Failure{Refusal::Failed, written.error()});
    }
    return Written{.stamp = *written, .sum = sumOf(bytesOf(file))};
}

void NoteDocument::save()
{
    m_pause.stop();
    m_longest.stop();
    if (isSaved() || !isEditable() || m_isWriting) {
        return;
    }
    if (m_trouble == Conflict || m_trouble == Gone) {
        (void)keepApart();
        return;
    }
    // It would bring what there was before.
    stopReading();
    m_isWriting = true;
    m_writtenRevision = m_text->revision();
    m_writing = QtConcurrent::run(write, m_path, current(), m_file.stamp, m_sum);
    m_writing.then(this, [this, round = m_round](const Outcome &outcome) {
        // Unless somebody could not wait for it.
        if (round == m_round && m_isWriting) {
            finishWriting(outcome);
        }
    });
}

void NoteDocument::finishWriting(const Outcome &outcome)
{
    m_isWriting = false;
    if (outcome) {
        m_file.stamp = outcome->stamp;
        m_sum = outcome->sum;
        if (m_hasKept) {
            m_drafts.drop(m_path);
            m_hasKept = false;
        }
        if (m_text->revision() == m_writtenRevision) {
            m_text->setModified(false);
        } else {
            m_pause.start(pause);
        }
        if (m_trouble != NoTrouble) {
            setTrouble(NoTrouble);
        }
        Q_EMIT written();
        return;
    }
    if (outcome.error().refusal == Refusal::Gone) {
        const QString place = movedTo();
        if (!place.isEmpty()) {
            follow(QUrl::fromLocalFile(place));
            m_pause.start(pause);
            return;
        }
    }
    switch (outcome.error().refusal) {
    case Refusal::Changed:
        setTrouble(Conflict);
        break;
    case Refusal::Gone:
        setTrouble(Gone);
        break;
    case Refusal::Failed:
        setTrouble(Unsaved, reasonFor(outcome.error().problem));
        break;
    }
    (void)keepApart();
}

bool NoteDocument::keepApart()
{
    m_hasKept = m_drafts.keep({.path = m_path, .text = plainText(*m_text), .when = QDateTime::currentDateTime()});
    return m_hasKept;
}

// The text that waits for the person, when the document gets another name.
void NoteDocument::takeDraftTo(const QString &path)
{
    if (m_draft && m_draft->path != path) {
        const QString before = std::exchange(m_draft->path, path);
        if (m_drafts.keep(*m_draft)) {
            m_drafts.drop(before);
        }
    }
}

bool NoteDocument::settle()
{
    m_pause.stop();
    m_longest.stop();
    if (m_isWriting) {
        finishWriting(m_writing.result());
        m_pause.stop();
    }
    if (isSaved() || !isEditable()) {
        return true;
    }
    if (m_trouble != Conflict && m_trouble != Gone) {
        stopReading();
        m_writtenRevision = m_text->revision();
        finishWriting(write(m_path, current(), m_file.stamp, m_sum));
        m_pause.stop();
    }
    return isSaved() || keepApart();
}

void NoteDocument::look()
{
    m_looking.stop();
    if (m_path.isEmpty() || m_isReading || m_isWriting) {
        return;
    }
    if (m_state == Refused) {
        begin(m_path);
        return;
    }
    const FileStamp now = FileStamp::of(m_path);
    if (now == m_file.stamp) {
        if (m_trouble == Gone) {
            isBack();
        }
        return;
    }
    if (now.exists()) {
        read();
        return;
    }
    const QString place = movedTo();
    if (!place.isEmpty()) {
        (void)follow(QUrl::fromLocalFile(place));
        return;
    }
    if (m_trouble != Gone) {
        setTrouble(Gone);
    }
    if (!isSaved()) {
        (void)keepApart();
    }
}

void NoteDocument::isBack()
{
    setTrouble(ownTrouble());
    // What was written meanwhile still has to go to the file.
    if (!isSaved()) {
        m_pause.start(pause);
    }
}

// Another name in the same folder.
QString NoteDocument::movedTo() const
{
    QDirIterator files(QFileInfo(m_path).path(), QDir::Files | QDir::Hidden);
    while (files.hasNext()) {
        const QString path = files.next();
        if (FileStamp::of(path).isSameFile(m_file.stamp)) {
            return path;
        }
    }
    return {};
}

bool NoteDocument::follow(const QUrl &file)
{
    const FileStamp before = FileStamp::of(m_path);
    const FileStamp now = FileStamp::of(file.toLocalFile());
    // Not every disc keeps the number of a file. The old name is still there when only its capital letters changed, on
    // a disc that does not see them.
    const bool isIt = now.isSameFile(m_file.stamp) ||
                      (now.exists() && now.size == m_file.stamp.size && now.modified == m_file.stamp.modified);
    if (m_path.isEmpty() || !isIt || (before.exists() && !before.isSameFile(now))) {
        return false;
    }
    const QString old = m_path;
    const bool hadKept = std::exchange(m_hasKept, false);
    takeDraftTo(file.toLocalFile());
    setPath(file.toLocalFile());
    // It goes along until the text is in the file.
    if (hadKept && !isSaved()) {
        (void)keepApart();
    }
    if (hadKept) {
        m_drafts.drop(old);
    }
    if (m_trouble == Gone) {
        isBack();
    }
    look();
    return true;
}

void NoteDocument::takeTheirs()
{
    m_drafts.drop(m_path);
    m_hasKept = false;
    m_draft.reset();
    m_sum.clear();
    m_text->setModified(false);
    read();
}

void NoteDocument::keepMine()
{
    m_file.stamp = FileStamp::of(m_path);
    QFile theirs(m_path);
    m_sum = theirs.open(QIODevice::ReadOnly) ? sumOf(theirs.read(mostText + 1)) : QByteArray();
    setTrouble(NoTrouble);
    save();
}

void NoteDocument::saveAgain(bool elsewhere)
{
    const QString before = m_path;
    const QFileInfo place(m_path);
    if (elsewhere || !place.dir().exists()) {
        setPath(pathInDocuments(place.fileName()));
    } else if (m_trouble != Gone || place.exists()) {
        // Only one more try.
        setTrouble(NoTrouble);
        save();
        return;
    }
    const auto written = writeTextFile(m_path, current());
    if (!written) {
        setPath(before);
        setTrouble(m_trouble == Gone ? Gone : Unsaved, reasonFor(written.error()));
        return;
    }
    if (m_hasKept) {
        m_drafts.drop(before);
        m_hasKept = false;
    }
    takeDraftTo(m_path);
    m_file.stamp = *written;
    m_file.isWritable = true;
    m_sum = sumOf(bytesOf(current()));
    m_text->setModified(false);
    setState(Open);
    setTrouble(ownTrouble());
    Q_EMIT this->written();
}

void NoteDocument::recover()
{
    if (!m_draft || !m_text) {
        return;
    }
    QTextCursor cursor(m_text);
    cursor.select(QTextCursor::Document);
    cursor.insertText(m_draft->text);
    m_draft.reset();
    m_hasKept = true; // Until it is written.
    // If that still does not work, there is a place to say it.
    m_file.isForeign = false;
    m_file.isWritable = true;
    setState(Open);
    setTrouble(NoTrouble);
}

void NoteDocument::dropDraft()
{
    m_drafts.drop(m_path);
    m_draft.reset();
    setState(Open);
    setTrouble(ownTrouble());
}

void NoteDocument::convert()
{
    m_file.isForeign = false;
    setState(Open);
    setTrouble(ownTrouble());
}

void NoteDocument::count()
{
    m_counting.stop();
    const QString text = m_text ? plainText(*m_text) : QString();
    int words = 0;
    int characters = 0;
    bool isInside = false;
    for (const QChar letter : text) {
        // Some letters take two of these.
        characters += letter.isLowSurrogate() ? 0 : 1;
        const bool isLetter = !letter.isSpace();
        words += isLetter && !isInside ? 1 : 0;
        isInside = isLetter;
    }
    if (words != m_words || characters != m_characters) {
        m_words = words;
        m_characters = characters;
        Q_EMIT countsChanged();
    }
    findWanted();
}

void NoteDocument::setCursor(int cursor)
{
    if (cursor != m_cursor) {
        m_cursor = cursor;
        findPlace();
    }
}

void NoteDocument::findPlace()
{
    int line = 1;
    int column = 1;
    if (m_text) {
        const QTextBlock block = m_text->findBlock(m_cursor);
        if (block.isValid()) {
            line = block.blockNumber() + 1;
            column = m_cursor - block.position() + 1;
        }
    }
    if (line != m_line || column != m_column) {
        m_line = line;
        m_column = column;
        Q_EMIT placeChanged();
    }
}

void NoteDocument::setWanted(const QString &wanted)
{
    if (wanted != m_wanted) {
        m_wanted = wanted;
        m_isStale = true;
        Q_EMIT wantedChanged();
        findWanted();
    }
}

void NoteDocument::findWanted()
{
    if (!m_isStale) {
        return;
    }
    m_isStale = false;
    QList<TextPart> parts;
    if (m_text && !m_wanted.isEmpty()) {
        parts = FoldedText(plainText(*m_text)).find(m_wanted);
    }
    const bool isOther = parts.size() != m_parts.size();
    m_parts = std::move(parts);
    if (isOther) {
        Q_EMIT matchesChanged();
    }
}

TextPart NoteDocument::next(int from, bool backwards)
{
    findWanted();
    if (m_parts.isEmpty()) {
        return {};
    }
    if (backwards) {
        const auto before = std::ranges::find_if(m_parts.crbegin(), m_parts.crend(), [from](const TextPart &part) {
            return part.from + part.length <= from;
        });
        return before != m_parts.crend() ? *before : m_parts.constLast();
    }
    const auto after = std::ranges::lower_bound(m_parts, from, {}, &TextPart::from);
    return after != m_parts.cend() ? *after : m_parts.constFirst();
}

int NoteDocument::replaceAll(const QString &with)
{
    findWanted();
    if (!isEditable() || m_parts.isEmpty()) {
        return 0;
    }
    const QString text = plainText(*m_text);
    const int count = matches();
    const int from = m_parts.constFirst().from;
    const int to = m_parts.constLast().from + m_parts.constLast().length;
    // All at once: many small changes would take long in a large text.
    QString result;
    int done = from;
    for (const TextPart &part : std::as_const(m_parts)) {
        result.append(QStringView(text).sliced(done, part.from - done)).append(with);
        done = part.from + part.length;
    }
    QTextCursor cursor(m_text);
    cursor.setPosition(from);
    cursor.setPosition(to, QTextCursor::KeepAnchor);
    cursor.insertText(result);
    return count;
}
} // namespace Orla
