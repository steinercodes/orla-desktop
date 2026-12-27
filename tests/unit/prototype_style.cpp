#include "prototype_style.h"

#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace
{
// Splits at a separator that is not inside parentheses, quotes or braces.
QStringList splitOutside(const QString &text, QChar separator)
{
    QStringList parts;
    qsizetype start = 0;
    int depth = 0;
    bool quoted = false;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar character = text[i];
        if (character == u'"') {
            quoted = !quoted;
        } else if (quoted) {
            continue;
        } else if (character == u'(') {
            ++depth;
        } else if (character == u')') {
            --depth;
        } else if (character == separator && depth == 0) {
            parts.append(text.sliced(start, i - start).trimmed());
            start = i + 1;
        }
    }
    parts.append(text.sliced(start).trimmed());
    return parts;
}

QHash<QString, QString> parseDeclarations(const QString &body)
{
    QHash<QString, QString> declarations;
    for (const QString &declaration : splitOutside(body, u';')) {
        const qsizetype colon = declaration.indexOf(u':');
        if (colon > 0) {
            declarations.insert(declaration.first(colon).trimmed(), declaration.sliced(colon + 1).trimmed());
        }
    }
    return declarations;
}
} // namespace

PrototypeStyle::PrototypeStyle(const QString &css)
{
    static const QRegularExpression comments(u"/\\*.*?\\*/"_s, QRegularExpression::DotMatchesEverythingOption);
    QString text = css;
    text.remove(comments);

    qsizetype position = 0;
    while (true) {
        const qsizetype open = text.indexOf(u'{', position);
        if (open < 0) {
            return;
        }
        qsizetype close = open + 1;
        for (int depth = 1; close < text.size(); ++close) {
            depth += text[close] == u'{' ? 1 : text[close] == u'}' ? -1 : 0;
            if (depth == 0) {
                break;
            }
        }
        const QString prelude = text.sliced(position, open - position).trimmed();
        if (!prelude.startsWith(u'@')) {
            const auto declarations = parseDeclarations(text.sliced(open + 1, close - open - 1));
            for (const QString &selector : splitOutside(prelude, u',')) {
                m_rules.append({selector, declarations});
            }
        }
        position = close + 1;
    }
}

QHash<QString, QString> PrototypeStyle::variables(const QStringList &selectors) const
{
    QHash<QString, QString> result;
    for (const QString &selector : selectors) {
        for (const Rule &rule : m_rules) {
            if (rule.selector != selector) {
                continue;
            }
            for (auto entry = rule.declarations.begin(); entry != rule.declarations.end(); ++entry) {
                if (entry.key().startsWith("--"_L1)) {
                    result.insert(entry.key(), entry.value());
                }
            }
        }
    }
    return result;
}

QString PrototypeStyle::declaration(const QString &selector, const QString &property) const
{
    QString value;
    for (const Rule &rule : m_rules) {
        if (rule.selector == selector && rule.declarations.contains(property)) {
            value = rule.declarations.value(property);
        }
    }
    return value;
}

QColor PrototypeStyle::color(const QString &value)
{
    if (value.startsWith(u'#')) {
        return QColor::fromString(value);
    }
    static const QRegularExpression numbers(
        u"^(?:rgba?\\()?\\s*(\\d+)[\\s,]+(\\d+)[\\s,]+(\\d+)(?:\\s*,\\s*([\\d.]+))?\\s*\\)?$"_s);
    const auto match = numbers.match(value);
    if (!match.hasMatch()) {
        return {};
    }
    QColor color(match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
    if (match.hasCaptured(4)) {
        color.setAlphaF(match.captured(4).toFloat());
    }
    return color;
}

QList<PrototypeShadow> PrototypeStyle::shadows(const QString &value)
{
    static const QRegularExpression layer(u"^0 (\\d+)(?:px)? (\\d+)px (.+)$"_s);
    QList<PrototypeShadow> layers;
    for (const QString &part : splitOutside(value, u',')) {
        const auto match = layer.match(part);
        if (!match.hasMatch()) {
            return {};
        }
        layers.append({match.captured(1).toDouble(), match.captured(2).toDouble(), color(match.captured(3))});
    }
    return layers;
}
