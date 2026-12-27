#pragma once

#include "expression.h"
#include "item_model.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <optional>

namespace Orla
{
// One of the history.
struct Calculation {
    Q_GADGET
    QML_VALUE_TYPE(calculation)
    Q_PROPERTY(QString written MEMBER written)
    Q_PROPERTY(QString result MEMBER result)

public:
    int id = 0;
    QString written{};
    QString result{};
    Expression expression{};

    bool operator==(const Calculation &other) const
    {
        return id == other.id;
    }
};

// What the keys of the calculator do, as in design/Calculadora.dc.html: the result is there while the person writes.
class Calculator : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // What was written, and what comes out of it, or what is wrong with it.
    Q_PROPERTY(QString expression READ expression NOTIFY changed)
    Q_PROPERTY(QString result READ result NOTIFY changed)
    Q_PROPERTY(bool wrong READ isWrong NOTIFY changed)
    // Of the computer: a comma or a point.
    Q_PROPERTY(QString comma READ comma CONSTANT)
    // The last ones, the newest first. Each row is a Calculation, as "entry".
    Q_PROPERTY(QAbstractItemModel *history READ history CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY remembered)

public:
    enum Key : quint8 {
        Zero,
        One,
        Two,
        Three,
        Four,
        Five,
        Six,
        Seven,
        Eight,
        Nine,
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
        Sine,
        Cosine,
        Tangent,
        Logarithm,
        NaturalLogarithm,
        Root,
        Parenthesis, // The one that is missing.
        Square,
        Inverse,
        Sign,
        Erase,
        Clear,
        Equals,
    };
    Q_ENUM(Key)

    static constexpr int most = 30;

    explicit Calculator(QObject *parent = nullptr);
    explicit Calculator(Notation notation, QObject *parent = nullptr);

    [[nodiscard]] QString expression() const;
    [[nodiscard]] QString result() const;
    [[nodiscard]] bool isWrong() const
    {
        return m_fault.has_value();
    }
    [[nodiscard]] QString comma() const
    {
        return m_notation.comma;
    }
    [[nodiscard]] QAbstractItemModel *history()
    {
        return &m_history;
    }
    [[nodiscard]] int count() const
    {
        return m_history.rowCount();
    }

    Q_INVOKABLE void press(Orla::Calculator::Key key);
    // A letter of the keyboard. False when it means nothing here.
    Q_INVOKABLE bool type(const QString &letter);
    // Writes that one again, to go on from there.
    Q_INVOKABLE void recall(int row);
    // The result, for other programs. False when there is none.
    Q_INVOKABLE [[nodiscard]] bool copy() const;
    // An expression of another program. False when it is something else.
    Q_INVOKABLE [[nodiscard]] bool paste();
    [[nodiscard]] bool take(const QString &text);

Q_SIGNALS:
    void changed();
    void remembered();
    // The person asked for the result: it is time to say it.
    void answered();

private:
    [[nodiscard]] bool endsNumber() const;
    void write(Token token);
    void writeDigit(int digit);
    void writeComma();
    void join(Symbol symbol);
    void closeAll();
    void turnSign();
    void invert();
    void answer();
    // What it is so far. What is not complete yet changes nothing.
    void show();

    Notation m_notation;
    Expression m_expression;
    QString m_result = QStringLiteral("0");
    std::optional<Fault> m_fault;
    // The expression is only the answer of the one before, which is still shown.
    bool m_isAnswer = false;
    QString m_answered;
    ItemModel<Calculation> m_history;
    int m_last = 0;
};
} // namespace Orla
