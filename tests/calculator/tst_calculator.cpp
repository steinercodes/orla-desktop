#include "calculator.h"
#include "calculator_preferences.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
const Notation brazilian{.comma = u","_s, .group = u"."_s};

// One key for each word: the name of its button, or a letter of the keyboard.
void press(Calculator &calculator, const QString &keys)
{
    const auto names = QMetaEnum::fromType<Calculator::Key>();
    for (const QString &key : keys.split(u' ', Qt::SkipEmptyParts)) {
        bool isName = false;
        const int value = names.keyToValue(key.toUtf8().constData(), &isName);
        if (isName) {
            calculator.press(static_cast<Calculator::Key>(value));
        } else {
            QVERIFY2(calculator.type(key), qPrintable(key));
        }
    }
}
} // namespace

// Spec 0030: what the keys write, the answers and their history.
class TestCalculator : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void keys_data();
    void keys();
    void theResultIsThereWhileWriting();
    void errorsAreSaidWhenAsked();
    void theAnswerIsSaid();
    void historyKeepsTheLastOnes();
    void anOldExpressionComesBack();
    void anExpressionHasAnEnd();
    void lettersOfTheKeyboard();
    void copiesAndPastes();
    void theModeIsKept();
};

void TestCalculator::keys_data()
{
    QTest::addColumn<QString>("expression");
    QTest::addColumn<QString>("result");
    const auto row = [](const char *keys, const QString &expression, const QString &result) {
        QTest::newRow(keys) << expression << result;
    };
    row("", u""_s, u"0"_s);
    row("7 + 8", u"7+8"_s, u"15"_s);
    row("7 + 8 =", u"7+8 ="_s, u"15"_s);
    row("7 + 8 = = =", u"7+8 ="_s, u"15"_s);
    row("7 + 8 = × 2", u"15×2"_s, u"30"_s);
    row("7 + 8 = 2", u"2"_s, u"2"_s);
    row("7 + 8 = ,", u"0,"_s, u"0"_s);
    row("7 + 8 = Pi", u"π"_s, u"3,14159265359"_s);
    row("7 + 8 = Parenthesis", u"("_s, u"15"_s);
    row("7 + 8 = Percent", u"15%"_s, u"0,15"_s);
    row("7 + 8 = Square", u"15^2"_s, u"225"_s);
    row("7 + 8 = Inverse", u"1÷(15)"_s, u"0,0666666666667"_s);
    row("7 + 8 = Erase", u""_s, u"0"_s);
    row("7 + 8 = Clear", u""_s, u"0"_s);
    row("1 ÷ 3 = × 3 =", u"0,3333333333333×3 ="_s, u"1"_s);
    // Only one comma in a number, and a zero before it.
    row(", 5", u"0,5"_s, u"0,5"_s);
    row("1 , 5 , 5", u"1,55"_s, u"1,55"_s);
    row("1 , 5 + , 5", u"1,5+0,5"_s, u"2"_s);
    row("Pi ,", u"π0,"_s, u"0"_s);
    // The last operator counts, and only a minus may come after another one.
    row("×", u""_s, u"0"_s);
    row("−", u"−"_s, u"0"_s);
    row("− ×", u""_s, u"0"_s);
    row("7 + ×", u"7×"_s, u"7"_s);
    row("7 × −", u"7×−"_s, u"7"_s);
    row("7 × − 2", u"7×−2"_s, u"−14"_s);
    row("7 × − +", u"7+"_s, u"7"_s);
    row("7 − −", u"7−"_s, u"7"_s);
    row("7 + −", u"7−"_s, u"7"_s);
    row("7 ^ − 1", u"7^−1"_s, u"0,1428571428571"_s);
    row("( ×", u"("_s, u"0"_s);
    row("( − 2", u"(−2"_s, u"−2"_s);
    row("7 × − − 2", u"7−2"_s, u"5"_s);
    // What needs a number before it.
    row("%", u""_s, u"0"_s);
    row("!", u""_s, u"0"_s);
    row("7 + %", u"7+"_s, u"7"_s);
    row("7 + Square", u"7+"_s, u"7"_s);
    row("Square", u""_s, u"0"_s);
    row(")", u""_s, u"0"_s);
    row("7 )", u"7"_s, u"7"_s);
    row("( 7 ) )", u"(7)"_s, u"7"_s);
    row("( + )", u"("_s, u"0"_s);
    // One key for both parentheses.
    row("Parenthesis 7 + 1 Parenthesis", u"(7+1)"_s, u"8"_s);
    row("7 Parenthesis 2", u"7(2"_s, u"14"_s);
    row("Parenthesis Parenthesis", u"(("_s, u"0"_s);
    row("Sine 3 0 Parenthesis × 4", u"sin(30)×4"_s, u"2"_s);
    // The sign.
    row("Sign", u"−"_s, u"0"_s);
    row("5 Sign", u"−5"_s, u"−5"_s);
    row("5 Sign Sign", u"5"_s, u"5"_s);
    row("5 Sign 5", u"−55"_s, u"−55"_s);
    row("5 + 2 Sign", u"−(5+2)"_s, u"−7"_s);
    row("5 + 2 Sign Sign", u"5+2"_s, u"7"_s);
    row("7 + 8 = Sign", u"−15"_s, u"−15"_s);
    row("7 + 8 = Sign Sign", u"15"_s, u"15"_s);
    row("7 + 8 = Sign + 5", u"−15+5"_s, u"−10"_s);
    row("7 + 8 = Sign ^ 2", u"(−15)^2"_s, u"225"_s);
    row("7 + 8 = Sign 3", u"3"_s, u"3"_s);
    row("5 + ( 2 Sign + 1", u"−(5+(2))+1"_s, u"−6"_s);
    row("5 + ( 2 Sign Sign", u"5+(2)"_s, u"7"_s);
    row("− ( 1 ) + ( 2 ) Sign", u"−(−(1)+(2))"_s, u"−1"_s);
    // One over it.
    row("Inverse 4", u"1÷(4"_s, u"0,25"_s);
    row("4 Inverse", u"1÷(4)"_s, u"0,25"_s);
    row("1 + 1 Inverse", u"1÷(1+1)"_s, u"0,5"_s);
    row("2 × Inverse 4", u"2×1÷(4"_s, u"0,5"_s);
    row("Sine 3 0 Inverse", u"1÷(sin(30))"_s, u"2"_s);
    // One piece at a time.
    row("1 2 Erase", u"1"_s, u"1"_s);
    row("1 Erase Erase", u""_s, u"0"_s);
    row("2 × Sine Erase", u"2×"_s, u"2"_s);
    row("Erase", u""_s, u"0"_s);
}

void TestCalculator::keys()
{
    QFETCH(QString, expression);
    QFETCH(QString, result);
    Calculator calculator(brazilian);
    press(calculator, QString::fromUtf8(QTest::currentDataTag()));
    QCOMPARE(calculator.expression(), expression);
    QCOMPARE(calculator.result(), result);
    QVERIFY(!calculator.isWrong());
}

void TestCalculator::theResultIsThereWhileWriting()
{
    Calculator calculator(brazilian);
    const QStringList results{u"1"_s, u"12"_s, u"12"_s, u"36"_s, u"36"_s, u"37"_s};
    for (qsizetype i = 0; i < results.size(); ++i) {
        const QSignalSpy changed(&calculator, &Calculator::changed);
        press(calculator, u"1 2 × 3 + 1"_s.split(u' ').at(i));
        QCOMPARE(calculator.result(), results.at(i));
        QCOMPARE(changed.count(), 1);
    }
}

void TestCalculator::errorsAreSaidWhenAsked()
{
    Calculator calculator(brazilian);
    const auto ask = [&](const QString &keys) {
        press(calculator, u"Clear "_s + keys + u" Equals"_s);
        return calculator.isWrong() ? calculator.result() : QString();
    };
    QCOMPARE(ask(u"1 ÷ 0"_s), u"Division by zero"_s);
    QCOMPARE(ask(u"1 +"_s), u"Incomplete expression"_s);
    QCOMPARE(ask(u"Root − 1"_s), u"Undefined result"_s);
    QCOMPARE(ask(u"9 ^ 9 ^ 9 ^ 9 ^ 9"_s), u"Number too large"_s);
    QCOMPARE(calculator.count(), 0);
    // It was only a moment ago, so what was written is still there to be corrected.
    press(calculator, u"Clear 1 ÷ 0 = 5"_s);
    QCOMPARE(calculator.expression(), u"1÷05"_s);
    QCOMPARE(calculator.result(), u"0,2"_s);
    QVERIFY(!calculator.isWrong());
    // The division by zero did not take the place of a result.
    press(calculator, u"Clear 6 ÷ 0"_s);
    QVERIFY(!calculator.isWrong());
    QCOMPARE(calculator.result(), u"6"_s);
    QCOMPARE(ask(u""_s), QString());
}

void TestCalculator::theAnswerIsSaid()
{
    Calculator calculator(brazilian);
    const QSignalSpy answered(&calculator, &Calculator::answered);
    press(calculator, u"= 1 + 1"_s);
    QCOMPARE(answered.count(), 0);
    press(calculator, u"="_s);
    QCOMPARE(answered.count(), 1);
    press(calculator, u"="_s);
    QCOMPARE(answered.count(), 1);
}

void TestCalculator::historyKeepsTheLastOnes()
{
    Calculator calculator(brazilian);
    const QSignalSpy remembered(&calculator, &Calculator::remembered);
    for (int i = 0; i < Calculator::most + 5; ++i) {
        press(calculator, u"Clear %1 + 1 ="_s.arg(i % 10));
    }
    QCOMPARE(remembered.count(), Calculator::most + 5);
    QCOMPARE(calculator.count(), Calculator::most);
    const QAbstractItemModel *rows = calculator.history();
    const auto entry = [rows](int row) { return rows->data(rows->index(row, 0), Qt::UserRole).value<Calculation>(); };
    QCOMPARE(entry(0).written, u"4+1"_s);
    QCOMPARE(entry(0).result, u"5"_s);
    QCOMPARE(entry(Calculator::most - 1).written, u"5+1"_s);
}

void TestCalculator::anOldExpressionComesBack()
{
    Calculator calculator(brazilian);
    press(calculator, u"1 ÷ 3 = × 3 = 8 + 8"_s);
    calculator.recall(5);
    calculator.recall(-1);
    QCOMPARE(calculator.expression(), u"8+8"_s);
    calculator.recall(0);
    QCOMPARE(calculator.expression(), u"0,3333333333333×3"_s);
    // With all the digits that it had.
    QCOMPARE(calculator.result(), u"1"_s);
    press(calculator, u"+ 1"_s);
    QCOMPARE(calculator.result(), u"2"_s);
    calculator.recall(1);
    QCOMPARE(calculator.expression(), u"1÷3"_s);
    QCOMPARE(calculator.count(), 2);
}

void TestCalculator::anExpressionHasAnEnd()
{
    Calculator calculator(brazilian);
    for (int i = 0; i < 300; ++i) {
        calculator.press(i % 2 == 0 ? Calculator::One : Calculator::Add);
    }
    QCOMPARE(calculator.expression().size(), mostTokens);
    for (const auto key :
         {Calculator::Sign, Calculator::Inverse, Calculator::Square, Calculator::Comma, Calculator::Sine}) {
        calculator.press(key);
        QVERIFY(calculator.expression().size() <= mostTokens);
    }
}

void TestCalculator::lettersOfTheKeyboard()
{
    Calculator calculator(brazilian);
    for (const auto &letter : {u"a"_s, u"$"_s, u" "_s, u"e"_s, u""_s, u"12"_s, u"\r"_s, u"\b"_s, u"'"_s}) {
        QVERIFY2(!calculator.type(letter), qPrintable(letter));
    }
    QCOMPARE(calculator.expression(), QString());
    press(calculator, u"2 * 3 . 5 / 7 - p ²"_s);
    QCOMPARE(calculator.expression(), u"2×3,5÷7−π^2"_s);
}

void TestCalculator::copiesAndPastes()
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    Calculator calculator(brazilian);
    press(calculator, u"1 2 3 4 , 5"_s);
    QVERIFY(calculator.copy());
    QCOMPARE(clipboard->text(), u"1.234,5"_s);
    press(calculator, u"Clear 2 ×"_s);
    QVERIFY(calculator.paste());
    QCOMPARE(calculator.expression(), u"2×1234,5"_s);
    QCOMPARE(calculator.result(), u"2.469"_s);
    // After an answer it begins again, and what is not an expression changes nothing.
    press(calculator, u"="_s);
    QVERIFY(!calculator.take(u"hello"_s));
    QVERIFY(!calculator.take(QString()));
    QVERIFY(!calculator.take(QString(5000, u'1')));
    QVERIFY(!calculator.take(QString(201, u'1')));
    QCOMPARE(calculator.expression(), u"2×1234,5 ="_s);
    QVERIFY(calculator.take(u"3 + 4"_s));
    QCOMPARE(calculator.expression(), u"3+4"_s);
    // Words are not a result.
    press(calculator, u"÷ 0 ="_s);
    QVERIFY(!calculator.copy());
    QCOMPARE(clipboard->text(), u"1.234,5"_s);
}

void TestCalculator::theModeIsKept()
{
    const QTemporaryDir folder;
    const QString file = folder.filePath(u"orlarc"_s);
    CalculatorPreferences preferences(KSharedConfig::openConfig(file, KConfig::SimpleConfig));
    QVERIFY(!preferences.isScientific());
    const QSignalSpy changed(&preferences, &CalculatorPreferences::changed);
    preferences.setScientific(true);
    preferences.setScientific(true);
    QCOMPARE(changed.count(), 1);
    const KConfig stored(file, KConfig::SimpleConfig);
    QCOMPARE(stored.group(u"Calculator"_s).readEntry("Scientific"), u"true"_s);
    // Anything else is the usual one.
    KConfig other(folder.filePath(u"other"_s), KConfig::SimpleConfig);
    KConfigGroup group = other.group(u"Calculator"_s);
    group.writeEntry("Scientific", "sometimes");
    QVERIFY(!CalculatorValues::read(group).scientific);
}

QTEST_MAIN(TestCalculator)
#include "tst_calculator.moc"
