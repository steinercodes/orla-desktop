#pragma once

#include <QByteArray>
#include <QString>

#include <mpfr.h>

#include <compare>

namespace Orla
{
// How numbers are written for this person.
struct Notation {
    QString comma = QStringLiteral(".");
    QString group{}; // Between the thousands. Empty for none.

    [[nodiscard]] static Notation ofThisPerson();
};

// A real number with 256 bits, about 77 digits. The functions round in the right way, and what has no value is not a
// number. Angles are in degrees, so those of a square or of a triangle are exact.
class Real
{
public:
    static constexpr mpfr_prec_t bits = 256;

    Real();
    explicit Real(unsigned long value);
    // As "12.5" or "1.5e+20".
    explicit Real(const QByteArray &text);
    Real(const Real &other);
    Real(Real &&other) noexcept;
    Real &operator=(const Real &other);
    Real &operator=(Real &&other) noexcept;
    ~Real();

    [[nodiscard]] bool isNumber() const;
    [[nodiscard]] bool isInfinite() const;
    [[nodiscard]] bool isInteger() const;
    std::partial_ordering operator<=>(const Real &other) const;
    bool operator==(const Real &other) const;

    Real operator-() const;
    // What is left of two almost equal numbers may only be what was lost when they were rounded. That is 0.
    friend Real operator+(const Real &a, const Real &b);
    friend Real operator-(const Real &a, const Real &b);
    friend Real operator*(const Real &a, const Real &b);
    friend Real operator/(const Real &a, const Real &b);

    [[nodiscard]] Real power(const Real &exponent) const;
    [[nodiscard]] Real root() const;
    [[nodiscard]] Real logarithm() const;
    [[nodiscard]] Real naturalLogarithm() const;
    [[nodiscard]] Real sine() const;
    [[nodiscard]] Real cosine() const;
    [[nodiscard]] Real tangent() const;
    // Of an integer that is not negative.
    [[nodiscard]] static Real factorial(unsigned long value);
    [[nodiscard]] unsigned long toInteger() const;
    [[nodiscard]] Real nearestInteger() const;
    [[nodiscard]] static Real pi();
    [[nodiscard]] static Real euler();

    // At most 13 digits, or 15 before the comma, and an exponent for what is very large or very small, so that it
    // always fits on a line.
    [[nodiscard]] QString text(const Notation &notation) const;

private:
    // The digits, without a comma, and how many of them come before it.
    struct Digits {
        QByteArray digits{};
        mpfr_exp_t before = 0;
    };
    [[nodiscard]] Digits digits(size_t count) const;
    static void dropRest(Real &sum, const Real &a, const Real &b);

    mpfr_t m_value;
};
} // namespace Orla
