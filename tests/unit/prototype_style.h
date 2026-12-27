#pragma once

#include <QColor>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

// One layer of a CSS shadow: 0 <y>px <blur>px <color>.
struct PrototypeShadow {
    double y = 0;
    double blur = 0;
    QColor color;
};

// Reads the frozen design/orla-kit.css, enough of it to compare tokens. Not a general CSS parser: rules inside
// @media, @container and @keyframes are skipped.
class PrototypeStyle
{
public:
    explicit PrototypeStyle(const QString &css);

    // Variables after applying the given :root selectors in order, the last one wins.
    [[nodiscard]] QHash<QString, QString> variables(const QStringList &selectors) const;
    // The value of a property in the rules with exactly this selector, empty when there is none.
    [[nodiscard]] QString declaration(const QString &selector, const QString &property) const;

    // "#rgb", "#rrggbb", "rgba(r,g,b,a)" and the "r g b" form of --frame. Invalid when it is none of them.
    [[nodiscard]] static QColor color(const QString &value);
    [[nodiscard]] static QList<PrototypeShadow> shadows(const QString &value);

private:
    struct Rule {
        QString selector;
        QHash<QString, QString> declarations;
    };
    QList<Rule> m_rules;
};
