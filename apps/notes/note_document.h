#pragma once

#include "note_drafts.h"
#include "text_file.h"
#include "text_search.h"

#include <KDirWatch>

#include <QFuture>
#include <QObject>
#include <QPointer>
#include <QQuickTextDocument>
#include <QTextBlockFormat>
#include <QTextCursor>
#include <QTimer>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <expected>
#include <optional>

class QTextDocument;

namespace Orla
{
// The document of a window: a text file, and the text that the person has in the editor. It writes the text by itself,
// and never over what another program wrote in the meantime. What could not be written waits in NoteDrafts.
class NoteDocument : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QQuickTextDocument *editor READ editor WRITE setEditor NOTIFY editorChanged)
    // Of each line, in percent of the natural one. Of what is opened from now on.
    Q_PROPERTY(double lineHeight MEMBER m_lineHeight)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(QUrl file READ file NOTIFY fileChanged)
    Q_PROPERTY(QString name READ name NOTIFY fileChanged)
    Q_PROPERTY(bool editable READ isEditable NOTIFY stateChanged)
    Q_PROPERTY(bool saved READ isSaved NOTIFY savedChanged)
    Q_PROPERTY(Trouble trouble READ trouble NOTIFY troubleChanged)
    // For the person: why it did not open, or why it could not be written.
    Q_PROPERTY(QString reason READ reason NOTIFY troubleChanged)
    // Of the text that is apart.
    Q_PROPERTY(QDateTime draftTime READ draftTime NOTIFY troubleChanged)
    Q_PROPERTY(int words READ words NOTIFY countsChanged)
    Q_PROPERTY(int characters READ characters NOTIFY countsChanged)
    // Where the person writes, and which line and column that is.
    Q_PROPERTY(int cursor READ cursor WRITE setCursor NOTIFY placeChanged)
    Q_PROPERTY(int line READ line NOTIFY placeChanged)
    Q_PROPERTY(int column READ column NOTIFY placeChanged)
    // What the person looks for in the text, and how many times it is there.
    Q_PROPERTY(QString wanted READ wanted WRITE setWanted NOTIFY wantedChanged)
    Q_PROPERTY(int matches READ matches NOTIFY matchesChanged)

public:
    enum State : quint8 { Empty, Loading, Open, Refused };
    Q_ENUM(State)
    enum Trouble : quint8 {
        NoTrouble,
        Conflict, // Another program wrote in the file, and there is something here that is not in it.
        Gone,     // The file is not there anymore.
        Unsaved,  // It could not be written.
        Drafted,  // There is a text that was not written the last time.
        Foreign,  // It is not in UTF-8.
        ReadOnly,
    };
    Q_ENUM(Trouble)

    explicit NoteDocument(QObject *parent = nullptr);
    ~NoteDocument() override;
    Q_DISABLE_COPY_MOVE(NoteDocument)

    [[nodiscard]] QQuickTextDocument *editor() const;
    void setEditor(QQuickTextDocument *editor);
    void setText(QTextDocument *text);
    void setDrafts(const NoteDrafts &drafts)
    {
        m_drafts = drafts;
    }
    [[nodiscard]] State state() const
    {
        return m_state;
    }
    [[nodiscard]] QUrl file() const
    {
        return m_path.isEmpty() ? QUrl() : QUrl::fromLocalFile(m_path);
    }
    [[nodiscard]] QString name() const;
    // Not while a text waits for the person to decide about it: what is written now would take its place.
    [[nodiscard]] bool isEditable() const
    {
        return m_state == Open && !m_file.isForeign && m_file.isWritable && !m_draft;
    }
    [[nodiscard]] bool isSaved() const;
    [[nodiscard]] Trouble trouble() const
    {
        return m_trouble;
    }
    [[nodiscard]] QString reason() const
    {
        return m_reason;
    }
    [[nodiscard]] QDateTime draftTime() const
    {
        return m_draft ? m_draft->when : QDateTime();
    }
    [[nodiscard]] int words() const
    {
        return m_words;
    }
    [[nodiscard]] int characters() const
    {
        return m_characters;
    }
    [[nodiscard]] int cursor() const
    {
        return m_cursor;
    }
    void setCursor(int cursor);
    [[nodiscard]] int line() const
    {
        return m_line;
    }
    [[nodiscard]] int column() const
    {
        return m_column;
    }
    [[nodiscard]] QString wanted() const
    {
        return m_wanted;
    }
    void setWanted(const QString &wanted);
    [[nodiscard]] int matches() const
    {
        return static_cast<int>(m_parts.size());
    }

    // Another file, or none. False when the text that is here could not be kept anywhere, and then nothing changes.
    Q_INVOKABLE bool open(const QUrl &file);
    // Writes what is not written yet, and waits for it. True when the text is safe, in its file or apart.
    Q_INVOKABLE bool settle();
    // No document, and nothing of this one is kept.
    Q_INVOKABLE void forget();
    // Now, in place of after a pause.
    Q_INVOKABLE void save();
    // Whether something happened with the file. It is also noticed without being asked, but not on every disc.
    Q_INVOKABLE void look();
    // It may have this name now. False when that is another file, which somebody else renamed.
    Q_INVOKABLE bool follow(const QUrl &file);

    // The answers to each trouble.
    Q_INVOKABLE void takeTheirs();
    Q_INVOKABLE void keepMine();
    // In the same place, or in the documents when that folder is gone or takes nothing.
    Q_INVOKABLE void saveAgain(bool elsewhere = false);
    Q_INVOKABLE void recover();
    Q_INVOKABLE void dropDraft();
    // It may be changed from now on. The first change writes it in UTF-8.
    Q_INVOKABLE void convert();

    // The next one from there on, or the last one before it, and around the ends. Empty when there is none.
    Q_INVOKABLE [[nodiscard]] Orla::TextPart next(int from, bool backwards = false);
    // Everything that is wanted, in one step to undo. Returns how many.
    Q_INVOKABLE int replaceAll(const QString &with);

Q_SIGNALS:
    void editorChanged();
    void stateChanged();
    void fileChanged();
    void savedChanged();
    void troubleChanged();
    void countsChanged();
    void placeChanged();
    void wantedChanged();
    void matchesChanged();
    // Another text comes to the editor, and then it is there. It is still the same document when another program
    // changed it, and "cursor" is where the person was.
    void aboutToShow();
    void shown(bool isSame, int cursor);
    // It was written, because of the person or by itself.
    void written();

private:
    struct Written {
        FileStamp stamp;
        QByteArray sum;
    };
    enum class Refusal : quint8 { Changed, Gone, Failed };
    struct Failure {
        Refusal refusal;
        TextProblem problem = TextProblem::Unwritable;
    };
    using Outcome = std::expected<Written, Failure>;
    using Reading = std::expected<TextFile, TextProblem>;

    [[nodiscard]] static Outcome write(const QString &path, const TextFile &file, const FileStamp &stamp,
                                       const QByteArray &sum);
    [[nodiscard]] TextFile current() const;
    [[nodiscard]] bool keepApart();
    void takeDraftTo(const QString &path);
    void begin(const QString &path);
    void read();
    void stopReading();
    void finishReading(const Reading &reading);
    void finishWriting(const Outcome &outcome);
    void put(const QString &text);
    void setState(State state);
    void setTrouble(Trouble trouble, const QString &reason = {});
    void setPath(const QString &path);
    // What there is to say about a file that is open and has no other trouble.
    [[nodiscard]] Trouble ownTrouble() const;
    // The file that was gone is there again.
    void isBack();
    [[nodiscard]] QString movedTo() const;
    void noticeChange();
    // What is pasted comes with lines of its own, closer to each other than the rest of the text.
    void keepSpacing(int from, int to);
    [[nodiscard]] QTextBlockFormat spacing() const;
    void count();
    void findPlace();
    void findWanted();

    QPointer<QQuickTextDocument> m_editor;
    QPointer<QTextDocument> m_text;
    double m_lineHeight = 100;
    QTextCursor m_unspaced; // Those that wait for it.
    NoteDrafts m_drafts;

    State m_state = Empty;
    Trouble m_trouble = NoTrouble;
    QString m_reason;
    QString m_path;
    TextFile m_file;  // Without its text, which is in the editor.
    QByteArray m_sum; // Of what the file had when it was read or written.
    std::optional<NoteDraft> m_draft;
    bool m_hasKept = false; // The text of now, or an older one, is in the drafts.

    bool m_isPutting = false;
    bool m_isWriting = false;
    bool m_isReading = false;
    // What an older one still brings does not count.
    int m_reading = 0;
    int m_round = 0;
    int m_writtenRevision = 0;
    QFuture<Outcome> m_writing;
    QTimer m_pause;
    QTimer m_longest;
    QTimer m_counting;
    QTimer m_looking;
    KDirWatch m_watch;

    int m_words = 0;
    int m_characters = 0;
    int m_cursor = 0;
    int m_line = 1;
    int m_column = 1;
    QString m_wanted;
    QList<TextPart> m_parts;
    bool m_isStale = false; // The parts are those of an older text.
};
} // namespace Orla
