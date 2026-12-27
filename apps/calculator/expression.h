#pragma once

#include "real.h"

#include <QList>
#include <QString>

#include <expected>
#include <memory>
#include <optional>

namespace Orla
{
enum class Symbol : quint8 {
    Digit,
    Comma,
    Add,
    Subtract,
    Multiply,
    Divide,
    Power,
    Percent,
    Factorial,
    Open,
    Close,
    Pi,
    Euler,
    // These open a parenthesis too.
    Sine,
    Cosine,
    Tangent,
    Logarithm,
    NaturalLogarithm,
    Root,
    Answer,
};

// One piece of an expression, as one key writes it and as one key erases it.
struct Token {
    Symbol symbol = Symbol::Digit;
    int digit = 0;
    // What came out of the expression before, with all of its digits.
    std::shared_ptr<const Real> answer{};
};
using Expression = QList<Token>;

// Nobody reads a longer one, and this bounds the work.
constexpr qsizetype mostTokens = 200;

enum class Fault : quint8 {
    Incomplete,
    DivisionByZero,
    Undefined, // As the root of a negative number.
    TooLarge,
};

[[nodiscard]] bool opens(Symbol symbol);
// +, −, ×, ÷ and ^.
[[nodiscard]] bool joins(Symbol symbol);
// Whether a number ends with it.
[[nodiscard]] bool endsNumber(Symbol symbol);
// Parentheses that are still open.
[[nodiscard]] int openCount(const Expression &expression);

// The rules of design/Calculadora.dc.html: a percentage in a sum is of what comes before it, two things side by side
// are multiplied, and parentheses at the end may be left out.
[[nodiscard]] std::expected<Real, Fault> valueOf(const Expression &expression);
[[nodiscard]] QString textOf(const Expression &expression, const Notation &notation);
// From a text of anybody, as "2 * (3,5 + 1)". Nothing when it has something else in it.
[[nodiscard]] std::optional<Expression> expressionFrom(const QString &text, const Notation &notation);
} // namespace Orla
