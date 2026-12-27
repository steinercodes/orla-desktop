#include "note_document.h"
#include "own_home.h"

#include <QSignalSpy>
#include <QTextCursor>
#include <QTextDocument>

using namespace Orla;
using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

// What happens with the text of a window and with its file (spec 0029, R2 to R5 and R8).
class NoteDocumentTest : public QObject
{
    Q_OBJECT

public:
    explicit NoteDocumentTest(const OwnHome &home) : m_home(home) {}

private:
    void write(const QByteArray &content) const
    {
        m_home.write(u"home/Documentos/nota.txt"_s, content);
    }
    [[nodiscard]] QByteArray read() const
    {
        return m_home.read(u"home/Documentos/nota.txt"_s);
    }
    [[nodiscard]] QString path() const
    {
        return m_home.path(u"home/Documentos/nota.txt"_s);
    }
    [[nodiscard]] QStringList drafts() const
    {
        return m_home.names(u"home/.local/state/orla/notes"_s);
    }
    [[nodiscard]] QString text() const
    {
        QString text = m_text->toRawText();
        return text.replace(QChar::ParagraphSeparator, u'\n');
    }
    // As a person, at the end.
    void type(const QString &letters) const
    {
        QTextCursor cursor(m_text.get());
        cursor.movePosition(QTextCursor::End);
        cursor.insertText(letters);
    }
    void open(const QByteArray &content)
    {
        write(content);
        QVERIFY(m_note->open(QUrl::fromLocalFile(path())));
        QTRY_COMPARE(m_note->state(), NoteDocument::Open);
    }
    // Nothing can be written there until this is gone.
    struct Closed {
        explicit Closed(QString folder) : name(std::move(folder))
        {
            QFile::setPermissions(name + u"/nota.txt"_s, QFile::ReadOwner);
            QFile::setPermissions(name, QFile::ReadOwner | QFile::ExeOwner);
        }
        ~Closed()
        {
            QFile::setPermissions(name, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            QFile::setPermissions(name + u"/nota.txt"_s, QFile::ReadOwner | QFile::WriteOwner);
        }
        Q_DISABLE_COPY_MOVE(Closed)
        QString name;
    };
    [[nodiscard]] QString folder() const
    {
        return m_home.path(u"home/Documentos"_s);
    }

private Q_SLOTS:
    void init()
    {
        m_text = std::make_unique<QTextDocument>();
        m_note = std::make_unique<NoteDocument>();
        m_note->setText(m_text.get());
    }
    void cleanup()
    {
        m_note->forget();
        m_note.reset();
        m_text.reset();
        const QStringList names = m_home.names(u"home/Documentos"_s);
        for (const QString &name : names) {
            QFile::remove(folder() + u'/' + name);
        }
        QCOMPARE(drafts(), QStringList());
    }

    void opensAndSaves()
    {
        const QSignalSpy shown(m_note.get(), &NoteDocument::shown);
        QCOMPARE(m_note->state(), NoteDocument::Empty);
        write("um\r\ndois");
        QVERIFY(m_note->open(QUrl::fromLocalFile(path())));
        QCOMPARE(m_note->state(), NoteDocument::Loading);
        QCOMPARE(m_note->name(), u"nota.txt"_s);
        QTRY_COMPARE(m_note->state(), NoteDocument::Open);
        QCOMPARE(shown.count(), 1);
        QCOMPARE(shown.at(0), QVariantList({false, 0}));
        QCOMPARE(text(), u"um\ndois"_s);
        QVERIFY(m_note->isSaved() && m_note->isEditable());
        // What was there before cannot come back.
        QVERIFY(!m_text->isUndoAvailable());

        const QSignalSpy written(m_note.get(), &NoteDocument::written);
        type(u" três"_s);
        QVERIFY(!m_note->isSaved());
        QCOMPARE(read(), "um\r\ndois");
        QTRY_COMPARE(read(), "um\r\ndois três");
        QTRY_VERIFY(m_note->isSaved());
        QCOMPARE(written.count(), 1);
        // Undone, it is saved again.
        m_text->undo();
        QVERIFY(!m_note->isSaved());
        QTRY_COMPARE(read(), "um\r\ndois");
        QTRY_VERIFY(m_note->isSaved());
        QTest::qWait(300);
        QCOMPARE(shown.count(), 1);
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
    }
    // One that never stops writing does not wait for a pause.
    void neverStops()
    {
        open("");
        QElapsedTimer clock;
        clock.start();
        while (read().isEmpty() && clock.elapsed() < 8000) {
            type(u"a"_s);
            QTest::qWait(100);
        }
        QVERIFY2(clock.elapsed() > 4000 && clock.elapsed() < 7000, qPrintable(QString::number(clock.elapsed())));
    }
    void settles()
    {
        open("um");
        type(u" dois"_s);
        QVERIFY(m_note->settle());
        QCOMPARE(read(), "um dois");
        QVERIFY(m_note->isSaved());
        // Also in the middle of another one.
        type(u" três"_s);
        m_note->save();
        type(u" quatro"_s);
        QVERIFY(m_note->settle());
        QCOMPARE(read(), "um dois três quatro");
        QTest::qWait(50);
        QVERIFY(m_note->isSaved());
        // And before another document.
        type(u"!"_s);
        m_home.write(u"home/Documentos/outra.txt"_s, "outra");
        QVERIFY(m_note->open(m_home.url(u"home/Documentos/outra.txt"_s)));
        QCOMPARE(read(), "um dois três quatro!");
        QTRY_COMPARE(text(), u"outra"_s);
        QVERIFY(m_note->isSaved());
    }

    void changedByOthers()
    {
        open("um\ndois");
        m_note->setCursor(4);
        const QSignalSpy shown(m_note.get(), &NoteDocument::shown);
        write("um\ndois\ntrês");
        QTRY_COMPARE(text(), u"um\ndois\ntrês"_s);
        QCOMPARE(shown.count(), 1);
        QCOMPARE(shown.at(0), QVariantList({true, 4}));
        QVERIFY(m_note->isSaved());
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        // The same bytes at another time are no change.
        QTest::qWait(20);
        write("um\ndois\ntrês");
        QTest::qWait(500);
        QCOMPARE(shown.count(), 1);
        type(u"!"_s);
        QTRY_COMPARE(read(), "um\ndois\ntrês!");
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        // By another file with the same name, as most editors do.
        m_home.write(u"home/Documentos/.novo"_s, "outro");
        QVERIFY(QFile::remove(path()) && QFile::rename(folder() + u"/.novo"_s, path()));
        QTRY_COMPARE(text(), u"outro"_s);
    }
    void conflict_data()
    {
        QTest::addColumn<bool>("mine");
        QTest::newRow("mine") << true;
        QTest::newRow("theirs") << false;
    }
    void conflict()
    {
        QFETCH(bool, mine);
        open("um");
        type(u" meu"_s);
        write("um deles");
        QTRY_COMPARE(m_note->trouble(), NoteDocument::Conflict);
        QVERIFY(!m_note->isSaved());
        // Nothing is lost, whatever happens next.
        QTRY_COMPARE(drafts().size(), 1);
        type(u" ainda"_s);
        QTest::qWait(900);
        QCOMPARE(read(), "um deles");
        QCOMPARE(text(), u"um meu ainda"_s);
        QCOMPARE(m_note->trouble(), NoteDocument::Conflict);
        if (mine) {
            m_note->keepMine();
            QTRY_COMPARE(read(), "um meu ainda");
        } else {
            m_note->takeTheirs();
            QTRY_COMPARE(text(), u"um deles"_s);
            QCOMPARE(read(), "um deles");
        }
        QTRY_VERIFY(m_note->isSaved());
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QCOMPARE(drafts(), QStringList());
    }
    // The other program was faster than any notice of it.
    void conflictAtTheLastMoment()
    {
        open("um");
        type(u" meu"_s);
        write("um deles");
        QVERIFY(m_note->settle());
        QCOMPARE(read(), "um deles");
        QCOMPARE(m_note->trouble(), NoteDocument::Conflict);
        QCOMPARE(drafts().size(), 1);
    }

    void renamed()
    {
        open("um");
        const QSignalSpy changed(m_note.get(), &NoteDocument::fileChanged);
        QVERIFY(QFile::rename(path(), folder() + u"/novo.txt"_s));
        QTRY_COMPARE(m_note->name(), u"novo.txt"_s);
        QCOMPARE(changed.count(), 1);
        type(u" dois"_s);
        QTRY_COMPARE(m_home.read(u"home/Documentos/novo.txt"_s), "um dois");
        QVERIFY(!QFileInfo::exists(path()));
        QTest::qWait(300);
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
    }
    void gone()
    {
        open("um");
        QVERIFY(QFile::remove(path()));
        QTRY_COMPARE(m_note->trouble(), NoteDocument::Gone);
        QCOMPARE(text(), u"um"_s);
        QVERIFY(!QFileInfo::exists(path()));
        // It came back by itself.
        write("um");
        QTRY_COMPARE(m_note->trouble(), NoteDocument::NoTrouble);

        QVERIFY(QFile::remove(path()));
        QTRY_COMPARE(m_note->trouble(), NoteDocument::Gone);
        type(u" dois"_s);
        QTest::qWait(900);
        QVERIFY(!QFileInfo::exists(path()));
        QCOMPARE(drafts().size(), 1);
        m_note->saveAgain();
        QCOMPARE(read(), "um dois");
        QVERIFY(m_note->isSaved());
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QCOMPARE(drafts(), QStringList());
        type(u"!"_s);
        QTRY_COMPARE(read(), "um dois!");
    }
    // What was written meanwhile goes to the file as soon as there is one again.
    void backWithSomethingWritten()
    {
        open("um");
        QVERIFY(QFile::remove(path()));
        QTRY_COMPARE(m_note->trouble(), NoteDocument::Gone);
        type(u" dois"_s);
        write("um");
        QTRY_COMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QTRY_COMPARE(read(), "um dois");
        QTRY_VERIFY(m_note->isSaved());
        QCOMPARE(drafts(), QStringList());
    }
    void goneWithItsFolder()
    {
        m_home.write(u"home/Documentos/Viagem/nota.txt"_s, "um");
        QVERIFY(m_note->open(m_home.url(u"home/Documentos/Viagem/nota.txt"_s)));
        QTRY_COMPARE(m_note->state(), NoteDocument::Open);
        QVERIFY(QDir(m_home.path(u"home/Documentos/Viagem"_s)).removeRecursively());
        QTRY_COMPARE(m_note->trouble(), NoteDocument::Gone);
        write("outra coisa");
        m_note->saveAgain();
        QCOMPARE(read(), "outra coisa");
        QCOMPARE(m_note->name(), u"nota 2.txt"_s);
        QCOMPARE(m_home.read(u"home/Documentos/nota 2.txt"_s), "um");
    }

    void cannotSave()
    {
        open("um");
        {
            const Closed closed(folder());
            type(u" dois"_s);
            QTRY_COMPARE(m_note->trouble(), NoteDocument::Unsaved);
            QVERIFY(!m_note->reason().isEmpty());
            QCOMPARE(read(), "um");
            QCOMPARE(drafts().size(), 1);
            // It goes on trying.
            type(u" três"_s);
            QTest::qWait(900);
            QCOMPARE(m_note->trouble(), NoteDocument::Unsaved);
            // The window may close: the text is safe.
            QVERIFY(m_note->settle());
        }
        m_note->saveAgain();
        QTRY_COMPARE(read(), "um dois três");
        QTRY_COMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QTRY_COMPARE(drafts(), QStringList());
    }
    void savesInAnotherPlace()
    {
        m_home.write(u"home/Fechada/nota.txt"_s, "um");
        QVERIFY(m_note->open(m_home.url(u"home/Fechada/nota.txt"_s)));
        QTRY_COMPARE(m_note->state(), NoteDocument::Open);
        const Closed closed(m_home.path(u"home/Fechada"_s));
        type(u" dois"_s);
        QTRY_COMPARE(m_note->trouble(), NoteDocument::Unsaved);
        m_note->saveAgain(true);
        QCOMPARE(m_note->file(), QUrl::fromLocalFile(path()));
        QCOMPARE(read(), "um dois");
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QCOMPARE(drafts(), QStringList());
    }
    void fullDisc()
    {
        const QString path = u"/mnt/nota.txt"_s;
        QFile rest(u"/mnt/resto"_s);
        QFile small(path);
        QVERIFY(small.open(QIODevice::WriteOnly) && small.write("um") == 2);
        small.close();
        QVERIFY(m_note->open(QUrl::fromLocalFile(path)));
        QTRY_COMPARE(m_note->state(), NoteDocument::Open);
        QVERIFY(rest.open(QIODevice::WriteOnly));
        while (rest.write(QByteArray(65536, 'x')) == 65536 && rest.flush()) {
        }
        rest.close();
        type(QString(200'000, u'y'));
        QTRY_COMPARE(m_note->trouble(), NoteDocument::Unsaved);
        QVERIFY(small.open(QIODevice::ReadOnly));
        QCOMPARE(small.readAll(), "um");
        small.close();
        QVERIFY(rest.remove());
        m_note->saveAgain();
        QTRY_COMPARE(small.size(), 200'002);
        QVERIFY(small.remove());
    }
    void recovers_data()
    {
        QTest::addColumn<bool>("wanted");
        QTest::newRow("recovered") << true;
        QTest::newRow("thrown away") << false;
    }
    // The program ended while it could not save.
    void recovers()
    {
        QFETCH(bool, wanted);
        open("um");
        {
            const Closed closed(folder());
            type(u" dois"_s);
            QTRY_COMPARE(m_note->trouble(), NoteDocument::Unsaved);
            m_note.reset();
        }
        m_text = std::make_unique<QTextDocument>();
        m_note = std::make_unique<NoteDocument>();
        m_note->setText(m_text.get());
        open("um");
        QCOMPARE(m_note->trouble(), NoteDocument::Drafted);
        QVERIFY(m_note->draftTime().secsTo(QDateTime::currentDateTime()) < 60);
        QCOMPARE(text(), u"um"_s);
        QVERIFY(m_note->isSaved());
        // Nothing is written over the only copy of it before the person decides.
        QVERIFY(!m_note->isEditable());
        type(u"x"_s);
        m_note->save();
        QTest::qWait(700);
        QCOMPARE(drafts().size(), 1);
        m_text->undo();
        if (wanted) {
            m_note->recover();
            QCOMPARE(text(), u"um dois"_s);
            QTRY_COMPARE(read(), "um dois");
            QTRY_VERIFY(m_note->isSaved());
            // Even that can be undone.
            m_text->undo();
            QCOMPARE(text(), u"um"_s);
        } else {
            m_note->dropDraft();
            QCOMPARE(text(), u"um"_s);
        }
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QVERIFY(m_note->isEditable());
        QTRY_COMPARE(drafts(), QStringList());
    }
    // And meanwhile the file goes away, or gets another name.
    void draftFollowsItsFile()
    {
        QVERIFY(NoteDrafts().keep({.path = path(), .text = u"um dois"_s, .when = QDateTime::currentDateTime()}));
        open("um");
        QCOMPARE(m_note->trouble(), NoteDocument::Drafted);
        QVERIFY(QFile::remove(path()));
        m_note->look();
        QCOMPARE(m_note->trouble(), NoteDocument::Gone);
        m_note->saveAgain();
        QCOMPARE(read(), "um");
        QCOMPARE(m_note->trouble(), NoteDocument::Drafted);
        const QString other = path() + u".outro.txt"_s;
        QVERIFY(QFile::rename(path(), other));
        QVERIFY(m_note->follow(QUrl::fromLocalFile(other)));
        QCOMPARE(m_note->trouble(), NoteDocument::Drafted);
        QVERIFY(!NoteDrafts().find(path()));
        QCOMPARE(NoteDrafts().find(other).value_or(NoteDraft{}).text, u"um dois"_s);
        // To close the document is not to throw it away.
        QVERIFY(QFile::remove(other));
        m_note->look();
        m_note->forget();
        QCOMPARE(drafts().size(), 1);
        NoteDrafts().drop(other);
    }
    void uselessDraft()
    {
        QVERIFY(NoteDrafts().keep({.path = path(), .text = u"igual"_s, .when = QDateTime::currentDateTime()}));
        open("igual");
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QCOMPARE(drafts(), QStringList());
    }

    void onlyToRead()
    {
        write("um");
        QVERIFY(QFile::setPermissions(path(), QFile::ReadOwner));
        QVERIFY(m_note->open(QUrl::fromLocalFile(path())));
        QTRY_COMPARE(m_note->state(), NoteDocument::Open);
        QCOMPARE(m_note->trouble(), NoteDocument::ReadOnly);
        QVERIFY(!m_note->isEditable());
        QCOMPARE(m_note->replaceAll(u"x"_s), 0);
    }
    void olderEncoding()
    {
        open("Mar\xE9");
        QCOMPARE(m_note->trouble(), NoteDocument::Foreign);
        QVERIFY(!m_note->isEditable());
        QCOMPARE(text(), u"Maré"_s);
        m_note->convert();
        QVERIFY(m_note->isEditable());
        QCOMPARE(m_note->trouble(), NoteDocument::NoTrouble);
        QCOMPARE(read(), "Mar\xE9");
        type(u"s"_s);
        QTRY_COMPARE(read(), "Marés");
    }
    void refuses()
    {
        write(QByteArray("\0\1\2", 3));
        QVERIFY(m_note->open(QUrl::fromLocalFile(path())));
        QTRY_COMPARE(m_note->state(), NoteDocument::Refused);
        QVERIFY(!m_note->reason().isEmpty());
        QVERIFY(!m_note->isEditable());
        QCOMPARE(text(), QString());
        // It is a text now.
        write("um");
        QTRY_COMPARE(m_note->state(), NoteDocument::Open);
        QCOMPARE(text(), u"um"_s);
        QVERIFY(m_note->open({}));
        QCOMPARE(m_note->state(), NoteDocument::Empty);
        QCOMPARE(m_note->file(), QUrl());
    }

    void counts()
    {
        open("Uma maré  baixa\n\n\U0001F30A fim");
        QCOMPARE(m_note->words(), 5);
        QCOMPARE(m_note->characters(), 22);
        m_note->setCursor(4);
        QCOMPARE(m_note->line(), 1);
        QCOMPARE(m_note->column(), 5);
        m_note->setCursor(18);
        QCOMPARE(m_note->line(), 3);
        QCOMPARE(m_note->column(), 2);
        type(u" outra"_s);
        QTRY_COMPARE(m_note->words(), 6);
    }

    void finds()
    {
        open("Maré alta, mare baixa e MARÉ morta");
        m_note->setWanted(u"maré"_s);
        QCOMPARE(m_note->matches(), 3);
        QCOMPARE(m_note->next(0), (TextPart{0, 4}));
        QCOMPARE(m_note->next(4), (TextPart{11, 4}));
        QCOMPARE(m_note->next(28), (TextPart{0, 4}));
        QCOMPARE(m_note->next(24, true), (TextPart{11, 4}));
        QCOMPARE(m_note->next(0, true), (TextPart{24, 4}));
        type(u" e outra maré"_s);
        QTRY_COMPARE(m_note->matches(), 4);

        QCOMPARE(m_note->replaceAll(u"onda"_s), 4);
        QCOMPARE(text(), u"onda alta, onda baixa e onda morta e outra onda"_s);
        QCOMPARE(m_note->replaceAll(u"x"_s), 0);
        m_text->undo();
        QCOMPARE(text(), u"Maré alta, mare baixa e MARÉ morta e outra maré"_s);
        QTRY_COMPARE(m_note->matches(), 4);
        // What it becomes may have what was looked for.
        QCOMPARE(m_note->replaceAll(u"maremoto"_s), 4);
        QCOMPARE(m_note->replaceAll({}), 4);
        QCOMPARE(text(), u"moto alta, moto baixa e moto morta e outra moto"_s);
        m_note->setWanted({});
        QCOMPARE(m_note->matches(), 0);
        QCOMPARE(m_note->next(0), TextPart());
    }

private:
    const OwnHome &m_home;
    std::unique_ptr<QTextDocument> m_text;
    std::unique_ptr<NoteDocument> m_note;
};

int main(int argc, char **argv)
{
    const OwnHome home;
    const QGuiApplication application(argc, argv);
    NoteDocumentTest test(home);
    return QTest::qExec(&test, argc, argv);
}

#include "tst_note_document.moc"
