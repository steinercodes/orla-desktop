#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

#include <optional>

namespace Orla
{
// A text that could not be written in its file.
struct NoteDraft {
    QString path{};
    QString text{};
    QDateTime when{};
};

// Where these texts wait until they are in their files, or until the person does not want them. Only this person can
// read them.
class NoteDrafts
{
public:
    explicit NoteDrafts(QString folder = defaultFolder());
    // In the state of the programs of this person.
    [[nodiscard]] static QString defaultFolder();

    // False when it could not be kept either.
    [[nodiscard]] bool keep(const NoteDraft &draft) const;
    [[nodiscard]] std::optional<NoteDraft> find(const QString &path) const;
    void drop(const QString &path) const;
    // Those whose file is not there anymore. When not even its folder is there, it may be on a disc that comes back:
    // only after some days.
    [[nodiscard]] QList<NoteDraft> lost() const;

private:
    [[nodiscard]] QString nameFor(const QString &path) const;
    [[nodiscard]] static std::optional<NoteDraft> read(const QString &name);

    QString m_folder;
};
} // namespace Orla
