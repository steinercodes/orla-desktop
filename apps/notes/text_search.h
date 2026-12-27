#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A part of a text.
struct TextPart {
    Q_GADGET
    QML_VALUE_TYPE(textPart)
    Q_PROPERTY(int from MEMBER from)
    Q_PROPERTY(int length MEMBER length)

public:
    int from = 0;
    int length = 0;

    bool operator==(const TextPart &) const = default;
};

// A text without accents or capital letters, which remembers where each letter comes from.
class FoldedText
{
public:
    explicit FoldedText(const QString &text);

    // Every place with these words, one after the other. An accent goes together with its letter.
    [[nodiscard]] QList<TextPart> find(const QString &words) const;
    [[nodiscard]] bool contains(const QString &words) const;

private:
    QString m_folded;
    QList<int> m_origins; // Of each letter, and at the end the length of the text.
};
} // namespace Orla
