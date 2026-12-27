#include "clipboard_keeper.h"

#include <KSystemClipboard>
#include <QMimeData>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using Orla::ClipboardKeeper;

namespace
{
// As the one of the session: what was copied is there while its program is.
class FakeClipboard : public KSystemClipboard
{
public:
    FakeClipboard() : KSystemClipboard(nullptr) {}
    void setMimeData(QMimeData *mime, QClipboard::Mode mode) override
    {
        QCOMPARE(mode, QClipboard::Clipboard);
        ++given;
        put(mime);
    }
    void clear(QClipboard::Mode) override
    {
        put(nullptr);
    }
    const QMimeData *mimeData(QClipboard::Mode mode) const override
    {
        return mode == QClipboard::Clipboard ? m_data.get() : nullptr;
    }
    void put(QMimeData *data)
    {
        m_data.reset(data);
        Q_EMIT changed(QClipboard::Clipboard);
    }

    int given = 0;

private:
    std::unique_ptr<QMimeData> m_data;
};

QMimeData *content(const QMap<QString, QByteArray> &formats)
{
    auto *data = new QMimeData;
    for (const auto &[format, bytes] : formats.asKeyValueRange()) {
        data->setData(format, bytes);
    }
    return data;
}
} // namespace

// Spec 0038: what was copied stays when the program that copied it ends, unless it is a secret.
class ClipboardKeeperTest : public QObject
{
    Q_OBJECT

private slots:
    void givesItBack()
    {
        FakeClipboard clipboard;
        const ClipboardKeeper keeper(clipboard);
        clipboard.put(content({{u"text/plain"_s, "maré"}, {u"text/html"_s, "<b>maré</b>"}}));
        QCOMPARE(clipboard.given, 0); // While the program is there, it is the one that answers.
        clipboard.put(nullptr);
        QCOMPARE(clipboard.given, 1);
        const QMimeData *data = clipboard.mimeData(QClipboard::Clipboard);
        QCOMPARE(data->text(), u"maré"_s);
        QCOMPARE(data->html(), u"<b>maré</b>"_s);
        // Something else takes its place, and is the one that comes back.
        clipboard.put(content({{u"text/plain"_s, "areia"}}));
        QCOMPARE(clipboard.given, 1);
        clipboard.put(nullptr);
        QCOMPARE(clipboard.mimeData(QClipboard::Clipboard)->text(), u"areia"_s);
        QVERIFY(!clipboard.mimeData(QClipboard::Clipboard)->hasHtml());
        // Even when it is taken away again.
        clipboard.put(nullptr);
        QCOMPARE(clipboard.mimeData(QClipboard::Clipboard)->text(), u"areia"_s);
    }

    void whatWasThereBefore()
    {
        FakeClipboard clipboard;
        clipboard.put(content({{u"text/plain"_s, "antes"}}));
        const ClipboardKeeper keeper(clipboard);
        clipboard.put(nullptr);
        QCOMPARE(clipboard.mimeData(QClipboard::Clipboard)->text(), u"antes"_s);
    }

    void files()
    {
        FakeClipboard clipboard;
        const ClipboardKeeper keeper(clipboard);
        const QMap<QString, QByteArray> cut{{u"text/uri-list"_s, "file:///concha\r\n"},
                                            {u"application/x-kde-cutselection"_s, "1"},
                                            {u"x-special/gnome-copied-files"_s, "cut\nfile:///concha"}};
        clipboard.put(content(cut));
        clipboard.put(nullptr);
        const QMimeData *data = clipboard.mimeData(QClipboard::Clipboard);
        QCOMPARE(data->formats().size(), cut.size());
        for (const auto &[format, bytes] : cut.asKeyValueRange()) {
            QCOMPARE(data->data(format), bytes);
        }
    }

    void onePicture_data()
    {
        QTest::addColumn<QStringList>("offered");
        QTest::addColumn<QString>("kept");
        QTest::newRow("png") << QStringList{u"image/bmp"_s, u"image/jpeg"_s, u"image/png"_s} << u"image/png"_s;
        QTest::newRow("jpeg") << QStringList{u"image/bmp"_s, u"image/jpeg"_s} << u"image/jpeg"_s;
        QTest::newRow("another") << QStringList{u"image/webp"_s} << u"image/webp"_s;
    }
    void onePicture()
    {
        QFETCH(const QStringList, offered);
        QFETCH(const QString, kept);
        FakeClipboard clipboard;
        const ClipboardKeeper keeper(clipboard);
        QMap<QString, QByteArray> formats{{u"application/x-something"_s, "?"}};
        for (const QString &format : offered) {
            formats[format] = format.toUtf8();
        }
        clipboard.put(content(formats));
        clipboard.put(nullptr);
        const QMimeData *data = clipboard.mimeData(QClipboard::Clipboard);
        QCOMPARE(data->formats(), QStringList{kept});
        QCOMPARE(data->data(kept), kept.toUtf8());
    }

    // The secret does not come back, and neither does what was there before it.
    void secret()
    {
        FakeClipboard clipboard;
        const ClipboardKeeper keeper(clipboard);
        clipboard.put(content({{u"text/plain"_s, "antes"}}));
        clipboard.put(content({{u"text/plain"_s, "segredo"}, {u"x-kde-passwordManagerHint"_s, "secret"}}));
        clipboard.put(nullptr);
        QCOMPARE(clipboard.given, 0);
        QVERIFY(!clipboard.mimeData(QClipboard::Clipboard));
    }

    // The lock screen puts a mark of its own while it is there.
    void screenThatLocks()
    {
        FakeClipboard clipboard;
        const ClipboardKeeper keeper(clipboard);
        clipboard.put(content({{u"text/plain"_s, "maré"}}));
        clipboard.put(content({{u"x-kde-lockscreen"_s, "ignore"}}));
        QCOMPARE(clipboard.given, 0);
        clipboard.put(nullptr);
        QCOMPARE(clipboard.mimeData(QClipboard::Clipboard)->text(), u"maré"_s);
    }

    void nothingToKeep_data()
    {
        QTest::addColumn<QString>("format");
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("empty text") << u"text/plain"_s << QByteArray();
        QTest::newRow("unknown") << u"application/x-something"_s << QByteArray("?");
        QTest::newRow("too big") << u"text/plain"_s << QByteArray(ClipboardKeeper::mostBytes + 1, 'a');
    }
    void nothingToKeep()
    {
        QFETCH(const QString, format);
        QFETCH(const QByteArray, bytes);
        FakeClipboard clipboard;
        const ClipboardKeeper keeper(clipboard);
        clipboard.put(nullptr);
        QCOMPARE(clipboard.given, 0);
        clipboard.put(content({{format, bytes}}));
        clipboard.put(nullptr);
        QCOMPARE(clipboard.given, 0);
    }
};

QTEST_GUILESS_MAIN(ClipboardKeeperTest)
#include "tst_clipboard_keeper.moc"
