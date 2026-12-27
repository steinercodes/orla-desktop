#include "real.h"

#include <QLocale>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr mpfr_rnd_t nearest = MPFR_RNDN;
constexpr mpfr_exp_t mostLostBits = 200;
// As in the design, but a whole number has all of its digits.
constexpr mpfr_exp_t usualDigits = 13;
constexpr mpfr_exp_t mostDigits = 15;
constexpr mpfr_exp_t mostZeros = 8; // After the comma: from 10^-9 on.
constexpr size_t digitsWithExponent = 9;
constexpr unsigned long circle = 360;
constexpr QChar minus(0x2212);
} // namespace

Notation Notation::ofThisPerson()
{
    const QLocale locale;
    return {.comma = locale.decimalPoint(), .group = locale.groupSeparator()};
}

Real::Real() : m_value{}
{
    mpfr_init2(m_value, bits);
    mpfr_set_zero(m_value, 1);
}

Real::Real(unsigned long value) : Real()
{
    mpfr_set_ui(m_value, value, nearest);
}

Real::Real(const QByteArray &text) : Real()
{
    if (mpfr_set_str(m_value, text.constData(), 10, nearest) != 0) {
        mpfr_set_nan(m_value);
    }
}

Real::Real(const Real &other) : Real()
{
    mpfr_set(m_value, other.m_value, nearest);
}

Real::Real(Real &&other) noexcept : Real()
{
    mpfr_swap(m_value, other.m_value);
}

Real &Real::operator=(const Real &other)
{
    if (this != &other) {
        mpfr_set(m_value, other.m_value, nearest);
    }
    return *this;
}

Real &Real::operator=(Real &&other) noexcept
{
    mpfr_swap(m_value, other.m_value);
    return *this;
}

Real::~Real()
{
    mpfr_clear(m_value);
}

bool Real::isNumber() const
{
    return mpfr_number_p(m_value) != 0;
}

bool Real::isInfinite() const
{
    return mpfr_inf_p(m_value) != 0;
}

bool Real::isInteger() const
{
    return mpfr_integer_p(m_value) != 0;
}

std::partial_ordering Real::operator<=>(const Real &other) const
{
    if (mpfr_unordered_p(m_value, other.m_value) != 0) {
        return std::partial_ordering::unordered;
    }
    return mpfr_cmp(m_value, other.m_value) <=> 0;
}

bool Real::operator==(const Real &other) const
{
    return mpfr_equal_p(m_value, other.m_value) != 0;
}

Real Real::operator-() const
{
    Real result;
    mpfr_neg(result.m_value, m_value, nearest);
    return result;
}

void Real::dropRest(Real &sum, const Real &a, const Real &b)
{
    if (mpfr_regular_p(sum.m_value) != 0 && mpfr_regular_p(a.m_value) != 0 && mpfr_regular_p(b.m_value) != 0 &&
        std::max(mpfr_get_exp(a.m_value), mpfr_get_exp(b.m_value)) - mpfr_get_exp(sum.m_value) > mostLostBits) {
        mpfr_set_zero(sum.m_value, 1);
    }
}

Real operator+(const Real &a, const Real &b)
{
    Real result;
    mpfr_add(result.m_value, a.m_value, b.m_value, nearest);
    Real::dropRest(result, a, b);
    return result;
}

Real operator-(const Real &a, const Real &b)
{
    Real result;
    mpfr_sub(result.m_value, a.m_value, b.m_value, nearest);
    Real::dropRest(result, a, b);
    return result;
}

Real operator*(const Real &a, const Real &b)
{
    Real result;
    mpfr_mul(result.m_value, a.m_value, b.m_value, nearest);
    return result;
}

Real operator/(const Real &a, const Real &b)
{
    Real result;
    mpfr_div(result.m_value, a.m_value, b.m_value, nearest);
    return result;
}

Real Real::power(const Real &exponent) const
{
    Real result;
    mpfr_pow(result.m_value, m_value, exponent.m_value, nearest);
    return result;
}

Real Real::root() const
{
    Real result;
    mpfr_sqrt(result.m_value, m_value, nearest);
    return result;
}

Real Real::logarithm() const
{
    Real result;
    mpfr_log10(result.m_value, m_value, nearest);
    return result;
}

Real Real::naturalLogarithm() const
{
    Real result;
    mpfr_log(result.m_value, m_value, nearest);
    return result;
}

Real Real::sine() const
{
    Real result;
    mpfr_sinu(result.m_value, m_value, circle, nearest);
    return result;
}

Real Real::cosine() const
{
    Real result;
    mpfr_cosu(result.m_value, m_value, circle, nearest);
    return result;
}

Real Real::tangent() const
{
    Real result;
    mpfr_tanu(result.m_value, m_value, circle, nearest);
    return result;
}

Real Real::factorial(unsigned long value)
{
    Real result;
    mpfr_fac_ui(result.m_value, value, nearest);
    return result;
}

Real Real::nearestInteger() const
{
    Real result;
    mpfr_rint(result.m_value, m_value, MPFR_RNDN);
    return result;
}

unsigned long Real::toInteger() const
{
    return mpfr_get_ui(m_value, nearest);
}

Real Real::pi()
{
    Real result;
    mpfr_const_pi(result.m_value, nearest);
    return result;
}

Real Real::euler()
{
    Real result;
    mpfr_exp(result.m_value, Real(1UL).m_value, nearest);
    return result;
}

Real::Digits Real::digits(size_t count) const
{
    Digits result;
    char *text = mpfr_get_str(nullptr, &result.before, 10, count, m_value, nearest);
    result.digits = text;
    mpfr_free_str(text);
    if (result.digits.startsWith('-')) {
        result.digits.remove(0, 1);
    }
    while (result.digits.endsWith('0')) {
        result.digits.chop(1);
    }
    return result;
}

QString Real::text(const Notation &notation) const
{
    if (mpfr_regular_p(m_value) == 0) {
        return isNumber() ? u"0"_s : QString();
    }
    const QString sign = mpfr_signbit(m_value) != 0 ? QString(minus) : QString();
    Digits found = digits(static_cast<size_t>(mostDigits));
    if (found.before > mostDigits || found.before < -mostZeros) {
        found = digits(digitsWithExponent);
        const mpfr_exp_t exponent = found.before - 1;
        const QString rest = QString::fromLatin1(found.digits.sliced(1));
        return sign + QLatin1Char(found.digits.front()) + (rest.isEmpty() ? QString() : notation.comma + rest) + u'e' +
               (exponent < 0 ? minus : QChar(u'+')) + QString::number(std::abs(exponent));
    }
    // The zeros after the comma take the place of digits.
    found = digits(static_cast<size_t>(std::max(usualDigits, found.before) + std::min<mpfr_exp_t>(found.before, 0)));
    const QString all = QString::fromLatin1(found.digits);
    const qsizetype before = std::max<qsizetype>(found.before, 0);
    QString whole = before == 0 ? u"0"_s : all.first(std::min(before, all.size())).leftJustified(before, u'0');
    for (qsizetype place = whole.size() - 3; place > 0 && !notation.group.isEmpty(); place -= 3) {
        whole.insert(place, notation.group);
    }
    const QString part =
        QString(std::max<qsizetype>(-found.before, 0), u'0') + all.sliced(std::min(before, all.size()));
    return sign + whole + (part.isEmpty() ? QString() : notation.comma + part);
}
} // namespace Orla
