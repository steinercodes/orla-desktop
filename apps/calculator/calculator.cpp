#include "calculator.h"

#include <QClipboard>
#include <QGuiApplication>

#include <array>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qsizetype mostPasted = 1000;

// Those of the keys that only write one piece. The ones before are the digits.
constexpr std::array symbols{Symbol::Comma,
                             Symbol::Add,
                             Symbol::Subtract,
                             Symbol::Multiply,
                             Symbol::Divide,
                             Symbol::Power,
                             Symbol::Percent,
                             Symbol::Factorial,
                             Symbol::Open,
                             Symbol::Close,
                             Symbol::Pi,
                             Symbol::Euler,
                             Symbol::Sine,
                             Symbol::Cosine,
                             Symbol::Tangent,
                             Symbol::Logarithm,
                             Symbol::NaturalLogarithm,
                             Symbol::Root};

QString wordsFor(Fault fault)
{
    switch (fault) {
    case Fault::DivisionByZero:
        return Calculator::tr("Division by zero");
    case Fault::Undefined:
        return Calculator::tr("Undefined result");
    case Fault::TooLarge:
        return Calculator::tr("Number too large");
    case Fault::Incomplete:
        break;
    }
    return Calculator::tr("Incomplete expression");
}

// "−(…)" from the first piece to the last one.
bool isTurned(const Expression &expression)
{
    if (expression.size() < 3 || expression.at(0).symbol != Symbol::Subtract ||
        expression.at(1).symbol != Symbol::Open || expression.last().symbol != Symbol::Close) {
        return false;
    }
    int open = 0;
    for (qsizetype i = 1; i < expression.size() - 1; ++i) {
        const Symbol symbol = expression.at(i).symbol;
        open += opens(symbol) ? 1 : symbol == Symbol::Close ? -1 : 0;
        if (open == 0) {
            return false;
        }
    }
    return true;
}

bool isPlainNumber(const Expression &expression, qsizetype from)
{
    return from < expression.size() &&
           std::all_of(
               expression.cbegin() + from, expression.cend(),
               [](const Token &one) { return one.symbol == Symbol::Digit || one.symbol == Symbol::Comma; });
}
} // namespace

Calculator::Calculator(QObject *parent) : Calculator(Notation::ofThisPerson(), parent) {}

Calculator::Calculator(Notation notation, QObject *parent) : QObject(parent), m_notation(std::move(notation)) {}

QString Calculator::expression() const
{
    return m_answered.isEmpty() ? textOf(m_expression, m_notation) : m_answered;
}

QString Calculator::result() const
{
    return m_fault ? wordsFor(*m_fault) : m_result;
}

bool Calculator::endsNumber() const
{
    return !m_expression.isEmpty() && Orla::endsNumber(m_expression.constLast().symbol);
}

void Calculator::press(Key key)
{
    if (key == Equals) {
        answer();
        return;
    }
    // Only something that goes on from the answer keeps it. The rest begins again.
    const bool goesOn = (key >= Add && key <= Factorial) || key == Square || key == Inverse || key == Sign;
    if (m_isAnswer && !goesOn) {
        m_expression.clear();
    }
    m_isAnswer = m_isAnswer && key == Sign;
    m_answered.clear();
    switch (key) {
    case Clear:
        m_expression.clear();
        break;
    case Erase:
        if (!m_expression.isEmpty()) {
            m_expression.removeLast();
        }
        break;
    case Comma:
        writeComma();
        break;
    case Add:
    case Subtract:
    case Multiply:
    case Divide:
    case Power:
        join(symbols.at(key - Comma));
        break;
    case Percent:
    case Factorial:
        if (endsNumber()) {
            write({.symbol = symbols.at(key - Comma)});
        }
        break;
    case Close:
        if (endsNumber() && openCount(m_expression) > 0) {
            write({.symbol = Symbol::Close});
        }
        break;
    case Parenthesis:
        write({.symbol = endsNumber() && openCount(m_expression) > 0 ? Symbol::Close : Symbol::Open});
        break;
    case Square:
        if (endsNumber()) {
            write({.symbol = Symbol::Power});
            write({.symbol = Symbol::Digit, .digit = 2});
        }
        break;
    case Inverse:
        invert();
        break;
    case Sign:
        turnSign();
        break;
    default:
        if (key <= Nine) {
            writeDigit(key);
        } else {
            write({.symbol = symbols.at(key - Comma)});
        }
    }
    show();
}

void Calculator::write(Token token)
{
    if (m_expression.size() < mostTokens) {
        m_expression.append(std::move(token));
    }
}

void Calculator::writeDigit(int digit)
{
    if (!m_expression.isEmpty() && m_expression.constLast().symbol == Symbol::Answer) {
        m_expression.removeLast();
    }
    write({.symbol = Symbol::Digit, .digit = digit});
}

void Calculator::writeComma()
{
    if (!m_expression.isEmpty() && m_expression.constLast().symbol == Symbol::Answer) {
        m_expression.removeLast();
    }
    bool hasDigits = false;
    for (auto token = m_expression.crbegin(); token != m_expression.crend(); ++token) {
        if (token->symbol == Symbol::Comma) {
            return;
        }
        if (token->symbol != Symbol::Digit) {
            break;
        }
        hasDigits = true;
    }
    if (!hasDigits) {
        write({.symbol = Symbol::Digit});
    }
    write({.symbol = Symbol::Comma});
}

void Calculator::join(Symbol symbol)
{
    const auto last = [this] {
        return m_expression.isEmpty() ? std::nullopt : std::optional(m_expression.constLast().symbol);
    };
    const bool isMinus = symbol == Symbol::Subtract;
    if (last() && joins(*last())) {
        // "×−" is a number below zero. Any other one takes the place of what was there.
        const bool keeps = isMinus && *last() != Symbol::Add && *last() != Symbol::Subtract;
        while (!keeps && last() && joins(*last())) {
            m_expression.removeLast();
        }
    }
    if (isMinus || (last() && !opens(*last()))) {
        write({.symbol = symbol});
    }
}

void Calculator::turnSign()
{
    if (m_expression.isEmpty()) {
        write({.symbol = Symbol::Subtract});
    } else if (m_isAnswer) {
        const Token &answer = m_expression.constFirst();
        m_expression = {{.symbol = Symbol::Answer, .answer = std::make_shared<const Real>(-*answer.answer)}};
    } else if (isTurned(m_expression)) {
        m_expression = m_expression.sliced(2, m_expression.size() - 3);
    } else if (m_expression.constFirst().symbol == Symbol::Subtract && isPlainNumber(m_expression, 1)) {
        m_expression.removeFirst();
    } else if (isPlainNumber(m_expression, 0)) {
        m_expression.prepend({.symbol = Symbol::Subtract});
    } else if (m_expression.size() + 3 <= mostTokens) {
        m_expression.prepend({.symbol = Symbol::Open});
        m_expression.prepend({.symbol = Symbol::Subtract});
        closeAll();
    }
}

void Calculator::closeAll()
{
    for (int open = openCount(m_expression); open > 0; --open) {
        write({.symbol = Symbol::Close});
    }
}

// One over all of it, or over what comes next.
void Calculator::invert()
{
    const Expression before{
        {.symbol = Symbol::Digit, .digit = 1}, {.symbol = Symbol::Divide}, {.symbol = Symbol::Open}};
    if (endsNumber() && m_expression.size() + 4 <= mostTokens) {
        m_expression = before + m_expression;
        closeAll();
    } else if (!endsNumber() && m_expression.size() + 3 <= mostTokens) {
        m_expression += before;
    }
}

void Calculator::show()
{
    m_fault.reset();
    if (m_expression.isEmpty()) {
        m_result = u"0"_s;
    } else if (const auto value = valueOf(m_expression)) {
        m_result = value->text(m_notation);
    }
    Q_EMIT changed();
}

void Calculator::answer()
{
    if (m_expression.isEmpty() || m_isAnswer) {
        return;
    }
    auto value = valueOf(m_expression);
    if (!value) {
        m_fault = value.error();
        Q_EMIT changed();
        Q_EMIT answered();
        return;
    }
    const QString written = textOf(m_expression, m_notation);
    m_fault.reset();
    m_result = value->text(m_notation);
    QList<Calculation> calculations = m_history.items();
    calculations.prepend(
        {.id = ++m_last, .written = written, .result = m_result, .expression = std::exchange(m_expression, {})});
    calculations.resize(std::min<qsizetype>(calculations.size(), most));
    m_history.setItems(calculations);
    write({.symbol = Symbol::Answer, .answer = std::make_shared<const Real>(*std::move(value))});
    m_answered = written + u" ="_s;
    m_isAnswer = true;
    Q_EMIT changed();
    Q_EMIT remembered();
    Q_EMIT answered();
}

bool Calculator::type(const QString &letter)
{
    if (letter.size() != 1) {
        return false;
    }
    if (letter == "="_L1) {
        press(Equals);
        return true;
    }
    if (letter == ","_L1 || letter == "."_L1) {
        press(Comma);
        return true;
    }
    if (letter == "p"_L1) {
        press(Pi);
        return true;
    }
    // A dead key writes "^2" as one letter.
    const auto tokens = letter == "e"_L1 ? std::nullopt : expressionFrom(letter, m_notation);
    if (!tokens) {
        return false;
    }
    for (const Token &token : *tokens) {
        if (token.symbol == Symbol::Digit) {
            press(static_cast<Key>(token.digit));
        } else {
            press(static_cast<Key>(Comma + std::distance(symbols.begin(), std::ranges::find(symbols, token.symbol))));
        }
    }
    return true;
}

void Calculator::recall(int row)
{
    if (row < 0 || row >= count()) {
        return;
    }
    m_expression = m_history.items().at(row).expression;
    m_isAnswer = false;
    m_answered.clear();
    show();
}

bool Calculator::copy() const
{
    if (m_fault) {
        return false;
    }
    QGuiApplication::clipboard()->setText(m_result);
    return true;
}

bool Calculator::paste()
{
    return take(QGuiApplication::clipboard()->text());
}

bool Calculator::take(const QString &text)
{
    const auto taken = text.size() <= mostPasted ? expressionFrom(text, m_notation) : std::nullopt;
    const Expression before = m_isAnswer ? Expression() : m_expression;
    if (!taken || before.size() + taken->size() > mostTokens) {
        return false;
    }
    m_expression = before + *taken;
    m_isAnswer = false;
    m_answered.clear();
    show();
    return true;
}
} // namespace Orla
