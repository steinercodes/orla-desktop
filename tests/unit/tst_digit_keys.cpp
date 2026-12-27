#include "digit_keys.h"

#include <QKeySequence>
#include <QTest>

#include <xkbcommon/xkbcommon.h>

using namespace Qt::StringLiterals;

// Which keys the digits of the main row are, in some layouts of keyboard.
class DigitKeysTest : public QObject
{
    Q_OBJECT

private slots:
    void keysOfALayout_data()
    {
        QTest::addColumn<QByteArray>("layout");
        QTest::addColumn<QString>("plain");
        QTest::addColumn<QString>("shifted");
        QTest::newRow("United States") << "us"_ba << u"1 2 3 4 5 6 7 8 9"_s << u"! @ # $ % ^ & * ("_s;
        QTest::newRow("Brazil") << "br"_ba << u"1 2 3 4 5 6 7 8 9"_s << u"! @ # $ % dead & * ("_s;
        QTest::newRow("France") << "fr"_ba << u"& É \" ' ( - È _ Ç"_s << u"1 2 3 4 5 6 7 8 9"_s;
        QTest::newRow("Russia") << "ru"_ba << u"1 2 3 4 5 6 7 8 9"_s << u"! \" № ; % : ? * ("_s;
        // A symbol means what it does in the first of them.
        QTest::newRow("two") << "us,de"_ba << u"1 2 3 4 5 6 7 8 9"_s << u"! @,\" #,§ $ % ^ &,/ * (,)"_s;
    }
    void keysOfALayout()
    {
        QFETCH(QByteArray, layout);
        const Orla::DigitRow row = Orla::digitRow(keymapOf(layout));
        QStringList plain;
        QStringList shifted;
        for (const Orla::DigitKeys &keys : row) {
            plain.append(text(keys.plain));
            shifted.append(text(keys.shifted));
        }
        QTEST(plain.join(u' '), "plain");
        QTEST(shifted.join(u' '), "shifted");
    }

    void damagedKeymap()
    {
        const Orla::DigitRow row = Orla::digitRow("not a keymap");
        QCOMPARE(row[1], (Orla::DigitKeys{.plain = {Qt::Key_2}, .shifted = {Qt::Key_At}}));
        QCOMPARE(row, Orla::digitRow({}));
    }

private:
    static QByteArray keymapOf(const QByteArray &layout)
    {
        xkb_context *context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
        const xkb_rule_names names{
            .rules = nullptr, .model = nullptr, .layout = layout.constData(), .variant = nullptr, .options = nullptr};
        xkb_keymap *keymap = xkb_keymap_new_from_names(context, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
        char *text = xkb_keymap_get_as_string(keymap, XKB_KEYMAP_FORMAT_TEXT_V1);
        const QByteArray result(text);
        free(text);
        xkb_keymap_unref(keymap);
        xkb_context_unref(context);
        return result;
    }
    static QString text(const QList<Qt::Key> &keys)
    {
        QStringList names;
        for (const Qt::Key key : keys) {
            names.append(key == Qt::Key_Dead_Diaeresis ? u"dead"_s
                                                       : QKeySequence(key).toString(QKeySequence::PortableText));
        }
        return names.join(u',');
    }
};

QTEST_GUILESS_MAIN(DigitKeysTest)

#include "tst_digit_keys.moc"
