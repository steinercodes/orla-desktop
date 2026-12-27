#include "expression.h"

#include <QElapsedTimer>
#include <QRandomGenerator>
#include <QTest>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
const Notation brazilian{.comma = u","_s, .group = u"."_s};
const Notation american{.comma = u"."_s, .group = u","_s};

QString nameOf(Fault fault)
{
    switch (fault) {
    case Fault::Incomplete:
        return u"incomplete"_s;
    case Fault::DivisionByZero:
        return u"zero"_s;
    case Fault::Undefined:
        return u"undefined"_s;
    case Fault::TooLarge:
        return u"large"_s;
    }
    return {};
}

QString resultOf(const QString &text)
{
    const auto expression = expressionFrom(text, brazilian);
    if (!expression) {
        return u"no expression"_s;
    }
    const auto value = valueOf(*expression);
    return value ? value->text(brazilian) : nameOf(value.error());
}

// Of a text that is right.
Expression pieces(const QString &text)
{
    return expressionFrom(text, brazilian).value_or(Expression());
}
} // namespace

// Spec 0030: the values of the calculator, and what it says when there is none.
class TestExpression : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void values_data();
    void values();
    void theLongestExpressionIsQuick_data();
    void theLongestExpressionIsQuick();
    void anyExpressionEnds();
    void anyTextIsHarmless();
    void whatOthersWrite_data();
    void whatOthersWrite();
    void numbersOfAnotherCountry();
    void writtenAgain_data();
    void writtenAgain();
    void digitsOnTheScreen_data();
    void digitsOnTheScreen();
    void anExactAnswerGoesOn();
    void numbersAreCopied();
};

void TestExpression::values_data()
{
    QTest::addColumn<QString>("result");
    const auto row = [](const char *written, const QString &result) { QTest::newRow(written) << result; };
    // The order of the operations.
    row("2+3×4", u"14"_s);
    row("(2+3)×4", u"20"_s);
    row("20÷4÷5", u"1"_s);
    row("10−4−3", u"3"_s);
    row("2^3^2", u"512"_s);
    row("−2^2", u"−4"_s);
    row("(−2)^2", u"4"_s);
    row("2^−2", u"0,25"_s);
    row("2×−3", u"−6"_s);
    row("−−5", u"5"_s);
    row("+5", u"5"_s);
    row("2^3!", u"64"_s);
    row("3!!", u"720"_s);
    row("(2+3", u"5"_s);
    row("((2+3)×2", u"10"_s);
    // Side by side.
    row("2π", u"6,28318530718"_s);
    row("2(3+4)", u"14"_s);
    row("(1+2)(3+4)", u"21"_s);
    row("(1+2)4", u"12"_s);
    row("2√(9)", u"6"_s);
    row("6÷2(1+2)", u"9"_s);
    row("πe", u"8,539734222674"_s);
    // Percentages.
    row("50%", u"0,5"_s);
    row("200+10%", u"220"_s);
    row("200−10%", u"180"_s);
    row("200×10%", u"20"_s);
    row("200÷10%", u"2.000"_s);
    row("100+10%+10%", u"121"_s);
    row("100+(10%)", u"100,1"_s);
    row("100+−10%", u"90"_s);
    row("100+50%×2", u"101"_s);
    row("10%^2", u"0,01"_s);
    row("2^50%", u"1,414213562373"_s);
    // Where numbers of two parts are not enough.
    row("0,1+0,2−0,3", u"0"_s);
    row("0,1+0,2", u"0,3"_s);
    row("1÷3×3", u"1"_s);
    row("1÷3+1÷3+1÷3−1", u"0"_s);
    row("√(2)^2−2", u"0"_s);
    row("1,1×1,1", u"1,21"_s);
    row("4,35×100", u"435"_s);
    row("999999999999999+1", u"1e+15"_s);
    row("123456789012345", u"123.456.789.012.345"_s);
    row("99999999999999−1", u"99.999.999.999.998"_s);
    row("2^100−2^100+1", u"1"_s);
    row("10^30+1−10^30", u"1"_s);
    // Functions, in degrees.
    row("sin(30)", u"0,5"_s);
    row("sin(180)", u"0"_s);
    row("sin(−90)", u"−1"_s);
    row("cos(60)", u"0,5"_s);
    row("cos(90)", u"0"_s);
    row("cos(0)", u"1"_s);
    row("tan(45)", u"1"_s);
    row("tan(180)", u"0"_s);
    row("sin(1000000000000)", u"−0,9848077530122"_s);
    row("sin(45)^2+cos(45)^2", u"1"_s);
    row("log(1000)", u"3"_s);
    row("log(0,001)", u"−3"_s);
    row("ln(e)", u"1"_s);
    row("ln(e^5)", u"5"_s);
    row("√(16)", u"4"_s);
    row("√(0)", u"0"_s);
    row("√(2)", u"1,414213562373"_s);
    row("0!", u"1"_s);
    row("5!", u"120"_s);
    row("20!", u"2,43290201e+18"_s);
    row("170!", u"7,25741562e+306"_s);
    row("171!÷170!", u"171"_s);
    row("(√(2)^2)!", u"2"_s);
    row("(0,1×30)!", u"6"_s);
    row("0^0", u"1"_s);
    row("(−8)^(1÷3)", u"undefined"_s);
    row("(−2)^3", u"−8"_s);
    // What has no value.
    row("1÷0", u"zero"_s);
    row("0÷0", u"zero"_s);
    row("1÷(2−2)", u"zero"_s);
    row("1÷sin(180)", u"zero"_s);
    row("0^−1", u"zero"_s);
    row("√(−1)", u"undefined"_s);
    row("log(0)", u"undefined"_s);
    row("log(−1)", u"undefined"_s);
    row("ln(0)", u"undefined"_s);
    row("tan(90)", u"undefined"_s);
    row("tan(270)", u"undefined"_s);
    row("tan(−90)", u"undefined"_s);
    row("1,5!", u"undefined"_s);
    row("(−3)!", u"undefined"_s);
    row("99999!", u"large"_s);
    row("9^9^9^9^9", u"large"_s);
    row("10^(10^30)", u"large"_s);
    row("sin(10^70)", u"large"_s);
    row("2+", u"incomplete"_s);
    row("2×", u"incomplete"_s);
    row("(", u"incomplete"_s);
    row("()", u"incomplete"_s);
    row("sin(", u"incomplete"_s);
    row("−", u"incomplete"_s);
    row("%", u"incomplete"_s);
    row("2)", u"incomplete"_s);
    row("×2", u"incomplete"_s);
    row("2%%", u"incomplete"_s);
}

void TestExpression::values()
{
    QFETCH(QString, result);
    QCOMPARE(resultOf(QString::fromUtf8(QTest::currentDataTag())), result);
}

void TestExpression::theLongestExpressionIsQuick_data()
{
    QTest::addColumn<QString>("piece");
    for (const char *piece : {"(", "−", "9^", "9!+", "√(", "sin(", "20000!+", "9!!+", "9!", "ln(9)^", "tan(8)÷"}) {
        QTest::newRow(piece) << QString::fromUtf8(piece);
    }
}

// The result comes with each key, so all of it has to take less than what a hand notices.
void TestExpression::theLongestExpressionIsQuick()
{
    QFETCH(QString, piece);
    Expression expression;
    while (expression.size() < mostTokens) {
        expression += pieces(piece);
    }
    expression.resize(mostTokens - 1);
    expression.append(Token{.symbol = Symbol::Digit, .digit = 9});
    QElapsedTimer time;
    time.start();
    const auto value = valueOf(expression);
    QVERIFY2(time.elapsed() < 250, qPrintable(u"%1 ms"_s.arg(time.elapsed())));
    if (value) {
        QVERIFY(value->text(brazilian).size() <= 24);
    }
}

void TestExpression::anyExpressionEnds()
{
    QRandomGenerator random(30);
    int values = 0;
    for (int round = 0; round < 20000; ++round) {
        Expression expression;
        // Few short ones have a value, and hardly any long one.
        const int length = random.bounded(1, round % 2 == 0 ? 6 : 60);
        for (int i = 0; i < length; ++i) {
            const auto symbol = static_cast<Symbol>(random.bounded(static_cast<int>(Symbol::Answer) + 1));
            expression.append(Token{.symbol = symbol, .digit = random.bounded(10)});
        }
        if (const auto value = valueOf(expression)) {
            QVERIFY(value->isNumber());
            const QString text = value->text(brazilian);
            QVERIFY2(!text.isEmpty() && text.size() <= 24, qPrintable(text));
            ++values;
        }
    }
    QVERIFY(values > 500);
}

void TestExpression::anyTextIsHarmless()
{
    QRandomGenerator random(31);
    const QString letters = u"0123456789.,+-*/^%!()=eEpix sqrtlogncosenπ√²³ \n\t"_s + QChar(0) + QChar(0xd83d);
    for (int round = 0; round < 20000; ++round) {
        QString text;
        const int length = random.bounded(1, 40);
        for (int i = 0; i < length; ++i) {
            text += letters.at(random.bounded(letters.size()));
        }
        if (const auto expression = expressionFrom(text, brazilian)) {
            QVERIFY(!expression->isEmpty() && expression->size() <= mostTokens);
            const auto value = valueOf(*expression);
            QVERIFY(!value || value->isNumber());
        }
    }
}

void TestExpression::whatOthersWrite_data()
{
    QTest::addColumn<QString>("result");
    const auto row = [](const char *written, const QString &result) { QTest::newRow(written) << result; };
    row("2 * (3,5 + 1)", u"9"_s);
    row("10/4", u"2,5"_s);
    row("7 x 6", u"42"_s);
    row("12:4", u"no expression"_s);
    row("3 - 5 =", u"−2"_s);
    row("  42\n", u"42"_s);
    row("1.234,56", u"1.234,56"_s);
    row("1,234.56", u"1.234,56"_s);
    row("1.234", u"1.234"_s);
    row("1.234.567", u"1.234.567"_s);
    row("1,234,567.5", u"1.234.567,5"_s);
    row("1.23", u"1,23"_s);
    row("0.125", u"0,125"_s);
    row("1234.567", u"1.234,567"_s);
    row(".5", u"0,5"_s);
    row(",5+1", u"1,5"_s);
    row("1.2.3", u"no expression"_s);
    row("1.23.456", u"no expression"_s);
    row("12.34,5", u"no expression"_s);
    row("1,2,3", u"no expression"_s);
    row("10 20", u"no expression"_s);
    row("1.5e-7", u"0,00000015"_s);
    row("2,5E+3", u"2.500"_s);
    row("1e999999999999", u"large"_s);
    row("2e", u"5,436563656918"_s);
    row("Sin (30)", u"0,5"_s);
    row("SQRT(16)", u"4"_s);
    row("√ (16)", u"4"_s);
    row("2pi", u"6,28318530718"_s);
    row("5²", u"25"_s);
    row("2¹⁰", u"1.024"_s);
    row("2–1", u"1"_s);
    row("", u"no expression"_s);
    row("=", u"no expression"_s);
    row("sin", u"no expression"_s);
    row("sin 30", u"no expression"_s);
    row("12 reais", u"no expression"_s);
    row("R$ 10", u"no expression"_s);
    row("rm -rf ~", u"no expression"_s);
    row("$(id)", u"no expression"_s);
    row("2+2; exit", u"no expression"_s);
    row("٣+٤", u"no expression"_s);
}

void TestExpression::whatOthersWrite()
{
    QFETCH(QString, result);
    QCOMPARE(resultOf(QString::fromUtf8(QTest::currentDataTag())), result);
}

void TestExpression::numbersOfAnotherCountry()
{
    const auto value = [](const QString &text, const Notation &notation) {
        const auto expression = expressionFrom(text, notation);
        return expression ? valueOf(*expression).value().text(notation) : QString();
    };
    QCOMPARE(value(u"1,234"_s, american), u"1,234"_s);
    QCOMPARE(value(u"1.234"_s, american), u"1.234"_s);
    QCOMPARE(value(u"1.234.567,5"_s, american), u"1,234,567.5"_s);
    // French: a small space that does not break.
    const Notation french{.comma = u","_s, .group = u"\u202f"_s};
    QCOMPARE(value(u"1234567,5"_s, french), u"1\u202f234\u202f567,5"_s);
    QCOMPARE(value(u"1\u202f234\u202f567,5"_s, french), u"1\u202f234\u202f567,5"_s);
}

void TestExpression::writtenAgain_data()
{
    QTest::addColumn<QString>("text");
    QTest::newRow("sum") << u"12,5+3×(4−1)÷2^2"_s;
    QTest::newRow("functions") << u"sin(30)+cos(1)−tan(2)×log(3)÷ln(4)^√(5)"_s;
    QTest::newRow("constants") << u"2πe!%"_s;
}

void TestExpression::writtenAgain()
{
    QFETCH(QString, text);
    QCOMPARE(textOf(pieces(text), brazilian), text);
}

void TestExpression::digitsOnTheScreen_data()
{
    QTest::addColumn<QByteArray>("number");
    QTest::addColumn<QString>("text");
    const auto row = [](const char *number, const QString &text) {
        QTest::newRow(number) << QByteArray(number) << text;
    };
    row("0", u"0"_s);
    row("-0", u"0"_s);
    row("100", u"100"_s);
    row("1000", u"1.000"_s);
    row("-1000", u"−1.000"_s);
    row("999999", u"999.999"_s);
    row("0.000000001", u"0,000000001"_s);
    row("0.00000000099", u"9,9e−10"_s);
    row("0.0000000012345678", u"0,0000000012346"_s);
    row("0.05", u"0,05"_s);
    row("999999999999999.4", u"999.999.999.999.999"_s);
    row("999999999999999.6", u"1e+15"_s);
    row("1234567890123456", u"1,23456789e+15"_s);
    row("1e15", u"1e+15"_s);
    row("-1.5e-20", u"−1,5e−20"_s);
    row("0.1234567890123456789", u"0,1234567890123"_s);
    row("0.9999999999999999", u"1"_s);
    row("-123456789012345.6", u"−123.456.789.012.346"_s);
    row("1234567.12345678", u"1.234.567,123457"_s);
    row("9999999999999.96", u"10.000.000.000.000"_s);
    row("12345.6789", u"12.345,6789"_s);
}

void TestExpression::digitsOnTheScreen()
{
    QFETCH(QByteArray, number);
    QFETCH(QString, text);
    QCOMPARE(Real(number).text(brazilian), text);
}

void TestExpression::anExactAnswerGoesOn()
{
    const auto third = std::make_shared<const Real>(valueOf(pieces(u"1÷3"_s)).value());
    Expression expression{Token{.symbol = Symbol::Answer, .answer = third}};
    QCOMPARE(textOf(expression, brazilian), u"0,3333333333333"_s);
    expression += pieces(u"×3"_s);
    QCOMPARE(valueOf(expression).value().text(brazilian), u"1"_s);
    // As a number of its own, also when it is below zero.
    const auto minusTwo = std::make_shared<const Real>(QByteArray("-2"));
    expression = {Token{.symbol = Symbol::Answer, .answer = minusTwo}};
    QCOMPARE(textOf(expression, brazilian), u"−2"_s);
    expression += pieces(u"^2"_s);
    QCOMPARE(textOf(expression, brazilian), u"(−2)^2"_s);
    QCOMPARE(valueOf(expression).value().text(brazilian), u"4"_s);
}

void TestExpression::numbersAreCopied()
{
    Real one(1UL);
    const Real copy = one;
    one = Real(2UL);
    QVERIFY(copy == Real(1UL) && one == Real(2UL));
    Real taken = std::move(one);
    QVERIFY(taken == Real(2UL));
    taken = copy;
    QVERIFY(taken == copy && !(taken < copy) && Real() < copy);
    const Real none = Real() / Real();
    QVERIFY(!none.isNumber() && !none.isInfinite() && !(none == none));
    QVERIFY((copy / Real()).isInfinite());
    QVERIFY(!Real(QByteArray("abc")).isNumber());
}

QTEST_APPLESS_MAIN(TestExpression)
#include "tst_expression.moc"
