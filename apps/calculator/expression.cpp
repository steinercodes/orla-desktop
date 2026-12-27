#include "expression.h"

#include <QCoreApplication>

#include <algorithm>
#include <array>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr unsigned long largestFactorial = 20000;

// The words of the functions, in the language of the person and in the one of most programs.
struct Word {
    Symbol symbol;
    const char *source;
    QStringView other;
};
constexpr std::array words{
    Word{Symbol::Sine, QT_TRANSLATE_NOOP("Calculator", "sin"), u"sin"},
    Word{Symbol::Cosine, QT_TRANSLATE_NOOP("Calculator", "cos"), u"cos"},
    Word{Symbol::Tangent, QT_TRANSLATE_NOOP("Calculator", "tan"), u"tan"},
    Word{Symbol::Logarithm, QT_TRANSLATE_NOOP("Calculator", "log"), u"log"},
    Word{Symbol::NaturalLogarithm, QT_TRANSLATE_NOOP("Calculator", "ln"), u"ln"},
    Word{Symbol::Root, "√", u"sqrt"},
};

QString translated(const Word &word)
{
    return QCoreApplication::translate("Calculator", word.source);
}

// What one letter means.
std::optional<Token> tokenOf(QChar letter)
{
    if (letter >= u'0' && letter <= u'9') {
        return Token{.symbol = Symbol::Digit, .digit = letter.unicode() - u'0'};
    }
    switch (letter.unicode()) {
    case u'+':
        return Token{.symbol = Symbol::Add};
    case u'-':
    case u'−':
    case u'–':
        return Token{.symbol = Symbol::Subtract};
    case u'*':
    case u'×':
    case u'·':
    case u'x':
        return Token{.symbol = Symbol::Multiply};
    case u'/':
    case u'÷':
        return Token{.symbol = Symbol::Divide};
    case u'^':
        return Token{.symbol = Symbol::Power};
    case u'%':
        return Token{.symbol = Symbol::Percent};
    case u'!':
        return Token{.symbol = Symbol::Factorial};
    case u'(':
        return Token{.symbol = Symbol::Open};
    case u')':
        return Token{.symbol = Symbol::Close};
    case u'π':
        return Token{.symbol = Symbol::Pi};
    case u'e':
        return Token{.symbol = Symbol::Euler};
    default:
        return std::nullopt;
    }
}

// The value of an expression, from the left to the right: a sum of products of powers.
class Evaluation
{
public:
    explicit Evaluation(const Expression &expression) : m_tokens(expression) {}

    std::expected<Real, Fault> run()
    {
        Real result = sum();
        if (!m_fault && !isAtEnd()) {
            m_fault = Fault::Incomplete;
        }
        if (m_fault) {
            return std::unexpected(*m_fault);
        }
        return result;
    }

private:
    struct Term {
        Real value{};
        bool isPercent = false;

        [[nodiscard]] Real number() const
        {
            return isPercent ? value / Real(100UL) : value;
        }
    };

    [[nodiscard]] bool isAtEnd() const
    {
        return m_fault || m_at >= m_tokens.size();
    }
    [[nodiscard]] bool isAt(Symbol symbol) const
    {
        return !isAtEnd() && m_tokens.at(m_at).symbol == symbol;
    }
    bool take(Symbol symbol)
    {
        const bool isThere = isAt(symbol);
        m_at += isThere ? 1 : 0;
        return isThere;
    }
    Real fail(Fault fault)
    {
        if (!m_fault) {
            m_fault = fault;
        }
        return {};
    }
    // What comes out of a step that may have no value.
    Real check(Real value)
    {
        if (value.isNumber()) {
            return value;
        }
        return fail(value.isInfinite() ? Fault::TooLarge : Fault::Undefined);
    }

    // NOLINTBEGIN(misc-no-recursion): at most one step for each token, and there are few of them.
    Real sum()
    {
        Real total = product().number();
        while (isAt(Symbol::Add) || isAt(Symbol::Subtract)) {
            const bool isAdded = take(Symbol::Add) || !take(Symbol::Subtract);
            const Term term = product();
            const Real part = term.isPercent ? total * term.number() : term.value;
            total = check(isAdded ? total + part : total - part);
        }
        return total;
    }
    Term product()
    {
        Term result = withSign();
        while (!isAtEnd()) {
            if (take(Symbol::Divide)) {
                const Real divisor = withSign().number();
                if (!m_fault && divisor == Real()) {
                    return {.value = fail(Fault::DivisionByZero)};
                }
                result = {.value = check(result.number() / divisor)};
            } else if (take(Symbol::Multiply) || beginsNumber()) {
                result = {.value = check(result.number() * withSign().number())};
            } else {
                break;
            }
        }
        return result;
    }
    [[nodiscard]] bool beginsNumber() const
    {
        const Symbol symbol = m_tokens.at(m_at).symbol;
        return opens(symbol) || symbol == Symbol::Digit || symbol == Symbol::Pi || symbol == Symbol::Euler ||
               symbol == Symbol::Answer;
    }
    Term withSign()
    {
        if (take(Symbol::Subtract)) {
            const Term term = withSign();
            return {.value = -term.value, .isPercent = term.isPercent};
        }
        return take(Symbol::Add) ? withSign() : power();
    }
    Term power()
    {
        Term base = withEnding();
        if (!take(Symbol::Power)) {
            return base;
        }
        const Real exponent = withSign().number();
        if (m_fault) {
            return {};
        }
        if (base.number() == Real() && exponent < Real()) {
            return {.value = fail(Fault::DivisionByZero)};
        }
        return {.value = check(base.number().power(exponent))};
    }
    Term withEnding()
    {
        Term term{.value = atom()};
        while (take(Symbol::Factorial)) {
            term.value = factorial(term.value);
        }
        term.isPercent = take(Symbol::Percent);
        return term;
    }
    Real factorial(const Real &value)
    {
        // The square of √(2) is 2, but for its last bits. This difference tells it, because it leaves them out.
        const Real whole = m_fault ? Real() : value.nearestInteger();
        if (m_fault || !whole.isNumber() || value - whole != Real() || whole < Real()) {
            return fail(Fault::Undefined);
        }
        return whole > Real(largestFactorial) ? fail(Fault::TooLarge) : check(Real::factorial(whole.toInteger()));
    }
    Real atom()
    {
        if (isAtEnd()) {
            return fail(Fault::Incomplete);
        }
        const Token &token = m_tokens.at(m_at);
        switch (token.symbol) {
        case Symbol::Digit:
        case Symbol::Comma:
            return number();
        case Symbol::Pi:
            ++m_at;
            return Real::pi();
        case Symbol::Euler:
            ++m_at;
            return Real::euler();
        case Symbol::Answer:
            ++m_at;
            return token.answer ? check(*token.answer) : fail(Fault::Incomplete);
        default:
            break;
        }
        if (!opens(token.symbol)) {
            return fail(Fault::Incomplete);
        }
        ++m_at;
        const Real inside = sum();
        take(Symbol::Close);
        return m_fault ? Real() : function(token.symbol, inside);
    }
    // NOLINTEND(misc-no-recursion)
    Real function(Symbol symbol, const Real &value)
    {
        const bool turns = symbol == Symbol::Sine || symbol == Symbol::Cosine || symbol == Symbol::Tangent;
        if (turns && (value > largestAngle || -value > largestAngle)) {
            return fail(Fault::TooLarge);
        }
        switch (symbol) {
        case Symbol::Sine:
            return value.sine();
        case Symbol::Cosine:
            return value.cosine();
        case Symbol::Tangent: {
            const Real tangent = value.tangent();
            return tangent.isNumber() ? tangent : fail(Fault::Undefined);
        }
        case Symbol::Logarithm:
            return value > Real() ? value.logarithm() : fail(Fault::Undefined);
        case Symbol::NaturalLogarithm:
            return value > Real() ? value.naturalLogarithm() : fail(Fault::Undefined);
        case Symbol::Root:
            return check(value.root());
        default:
            return value;
        }
    }
    Real number()
    {
        QByteArray digits;
        bool hasComma = false;
        while (isAt(Symbol::Digit) || (!hasComma && isAt(Symbol::Comma))) {
            const Token &token = m_tokens.at(m_at++);
            hasComma |= token.symbol == Symbol::Comma;
            digits += token.symbol == Symbol::Comma ? '.' : static_cast<char>('0' + token.digit);
        }
        return digits == "." ? fail(Fault::Incomplete) : Real(digits);
    }

    const Expression &m_tokens;
    qsizetype m_at = 0;
    std::optional<Fault> m_fault;
    // Beyond it, not even which turn it is in would be right.
    const Real largestAngle{QByteArray("1e60")};
};

// As keyboards write "^2" with a dead key, and texts with a small letter. -1 for another one.
int raisedDigit(QChar letter)
{
    return static_cast<int>(u"⁰¹²³⁴⁵⁶⁷⁸⁹"_s.indexOf(letter));
}

// The next number of a text, with the separators that its writer used.
struct Written {
    QByteArray digits{}; // With a point, and an exponent when it has one.
    bool hasExponent = false;
    bool isValid = true;
    qsizetype end = 0;
};

bool isDigit(const QString &text, qsizetype at)
{
    return at < text.size() && text.at(at) >= u'0' && text.at(at) <= u'9';
}

// Without the spaces that only part the thousands: those that do not break a line, between two digits.
QString joined(const QString &text)
{
    QString result;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const bool isJoint = text.at(i) == QChar::Nbsp || text.at(i) == QChar(0x202f) || text.at(i) == QChar(0x2009);
        if (!isJoint || i == 0 || !isDigit(text, i - 1) || !isDigit(text, i + 1)) {
            result += text.at(i);
        }
    }
    return result;
}

Written numberAt(const QString &text, qsizetype from, const Notation &notation)
{
    Written result{.end = from};
    while (isDigit(text, result.end) ||
           (result.end < text.size() && (text.at(result.end) == u'.' || text.at(result.end) == u','))) {
        ++result.end;
    }
    const QString all = text.sliced(from, result.end - from);
    // Of two kinds, the last one is the comma. A single one of the thousands has three digits after it.
    const qsizetype point = all.lastIndexOf(u'.');
    const qsizetype comma = all.lastIndexOf(u',');
    const QChar last = point > comma ? u'.' : u',';
    const qsizetype place = std::max(point, comma);
    const bool isAlone = all.count(last) == 1;
    const bool looksLikeGroup =
        notation.group == last && all.size() - place == 4 && place > 0 && place <= 3 && all.front() != u'0';
    const bool isComma = place >= 0 && isAlone && ((point >= 0 && comma >= 0) || !looksLikeGroup);
    qsizetype sinceGroup = -1; // Digits after the last separator of the thousands.
    for (qsizetype i = 0; i <= all.size(); ++i) {
        const bool isGroup = i < all.size() && !all.at(i).isDigit() && !(i == place && isComma);
        if (i == all.size() || !all.at(i).isDigit()) {
            // Three of them, or it is not that kind of separator.
            result.isValid &= sinceGroup < 0 || sinceGroup == 3;
            result.isValid &= !isGroup || (i > 0 && (sinceGroup == 3 || i <= 3) && !(isComma && i > place));
            sinceGroup = isGroup ? 0 : -1;
            result.digits += i == place && isComma ? "." : "";
        } else {
            result.digits += all.at(i).toLatin1();
            sinceGroup += sinceGroup >= 0 ? 1 : 0;
        }
    }
    // Of a program: 1.5e-7. A single "e" is the number of Euler.
    if (result.end < text.size() && (text.at(result.end) == u'e' || text.at(result.end) == u'E')) {
        const QChar sign = result.end + 1 < text.size() ? text.at(result.end + 1) : QChar();
        const bool hasSign = sign == u'+' || sign == u'-' || sign == u'−';
        qsizetype end = result.end + (hasSign ? 2 : 1);
        if (isDigit(text, end)) {
            result.hasExponent = true;
            result.digits += hasSign && sign != u'+' ? "e-" : "e+";
            while (isDigit(text, end)) {
                result.digits += text.at(end++).toLatin1();
            }
            result.end = end;
        }
    }
    return result;
}
} // namespace

bool opens(Symbol symbol)
{
    return symbol == Symbol::Open || (symbol >= Symbol::Sine && symbol <= Symbol::Root);
}

bool joins(Symbol symbol)
{
    return symbol >= Symbol::Add && symbol <= Symbol::Power;
}

bool endsNumber(Symbol symbol)
{
    return !opens(symbol) && !joins(symbol);
}

int openCount(const Expression &expression)
{
    int count = 0;
    for (const Token &token : expression) {
        count += opens(token.symbol) ? 1 : token.symbol == Symbol::Close ? -1 : 0;
    }
    return count;
}

std::expected<Real, Fault> valueOf(const Expression &expression)
{
    return Evaluation(expression).run();
}

QString textOf(const Expression &expression, const Notation &notation)
{
    const Notation plain{.comma = notation.comma};
    QString text;
    for (qsizetype i = 0; i < expression.size(); ++i) {
        const Token &token = expression.at(i);
        const auto word = std::ranges::find(words, token.symbol, &Word::symbol);
        if (word != words.end()) {
            text += translated(*word) + u'(';
            continue;
        }
        switch (token.symbol) {
        case Symbol::Digit:
            text += QChar(u'0' + token.digit);
            break;
        case Symbol::Comma:
            text += notation.comma;
            break;
        case Symbol::Answer: {
            const QString number = token.answer ? token.answer->text(plain) : QString();
            const bool isApart = i == 0 && (expression.size() == 1 || expression.at(1).symbol != Symbol::Power);
            text += number.startsWith(QChar(0x2212)) && !isApart ? u'(' + number + u')' : number;
            break;
        }
        default:
            text += u"??+−×÷^%!()πe"_s.at(static_cast<int>(token.symbol));
        }
    }
    return text;
}

std::optional<Expression> expressionFrom(const QString &text, const Notation &notation)
{
    Expression result;
    QString rest = joined(text.toLower()).simplified();
    if (rest.endsWith(u'=')) {
        rest.chop(1);
    }
    for (qsizetype at = 0; at < rest.size() && result.size() <= mostTokens;) {
        const QChar letter = rest.at(at);
        if (letter.isSpace()) {
            ++at;
            // Two numbers, and nobody knows what between them.
            if (at > 1 && isDigit(rest, at - 2) && isDigit(rest, at)) {
                return std::nullopt;
            }
            continue;
        }
        if (isDigit(rest, at) || ((letter == u',' || letter == u'.') && isDigit(rest, at + 1))) {
            const Written number = numberAt(rest, at, notation);
            if (!number.isValid) {
                return std::nullopt;
            }
            at = number.end;
            if (number.hasExponent) {
                result.append(Token{.symbol = Symbol::Answer, .answer = std::make_shared<const Real>(number.digits)});
                continue;
            }
            for (const char digit : number.digits) {
                result.append(digit == '.' ? Token{.symbol = Symbol::Comma}
                                           : Token{.symbol = Symbol::Digit, .digit = digit - '0'});
            }
            continue;
        }
        const auto word = std::ranges::find_if(words, [&](const Word &one) {
            const QString own = translated(one);
            const QStringView here = QStringView(rest).sliced(at);
            return here.startsWith(own) || here.startsWith(one.other);
        });
        if (word != words.end()) {
            const QString own = translated(*word);
            at += QStringView(rest).sliced(at).startsWith(own) ? own.size() : word->other.size();
            while (at < rest.size() && rest.at(at).isSpace()) {
                ++at;
            }
            if (at == rest.size() || rest.at(at) != u'(') {
                return std::nullopt;
            }
            ++at;
            result.append(Token{.symbol = word->symbol});
            continue;
        }
        if (QStringView(rest).sliced(at).startsWith("pi"_L1)) {
            result.append(Token{.symbol = Symbol::Pi});
            at += 2;
            continue;
        }
        if (const int digit = raisedDigit(letter); digit >= 0) {
            // More of them are one exponent.
            if (at == 0 || raisedDigit(rest.at(at - 1)) < 0) {
                result.append(Token{.symbol = Symbol::Power});
            }
            result.append(Token{.symbol = Symbol::Digit, .digit = digit});
            ++at;
            continue;
        }
        const auto token = tokenOf(letter);
        if (!token) {
            return std::nullopt;
        }
        result.append(*token);
        ++at;
    }
    return result.isEmpty() || result.size() > mostTokens ? std::nullopt : std::optional(result);
}
} // namespace Orla
