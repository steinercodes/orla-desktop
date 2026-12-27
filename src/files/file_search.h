#pragma once

#include "file_list.h"

#include <thread>

namespace Orla
{
// What has a text in its name, in a folder and in what is inside of it. Neither the case nor the accents matter.
class FileSearch : public FileList
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString text READ text WRITE setText NOTIFY textChanged)
    Q_PROPERTY(QUrl folder READ folder WRITE setFolder NOTIFY folderChanged)
    // How many are enough. The nearest ones to the folder come first.
    Q_PROPERTY(int limit MEMBER m_limit NOTIFY limitChanged)
    // There may be more than the ones that are shown.
    Q_PROPERTY(bool cut READ isCut NOTIFY loadingChanged)
    // All of them as one value, for a short list. They only change when others are known, so that nothing blinks while
    // the person writes.
    Q_PROPERTY(QList<Orla::FileEntry> first READ first NOTIFY firstChanged)

public:
    explicit FileSearch(QObject *parent = nullptr);

    [[nodiscard]] QString text() const
    {
        return m_text;
    }
    void setText(const QString &text);
    [[nodiscard]] QUrl folder() const
    {
        return m_folder;
    }
    void setFolder(const QUrl &folder);
    [[nodiscard]] bool isCut() const
    {
        return m_isCut;
    }
    [[nodiscard]] QList<FileEntry> first() const
    {
        return m_first;
    }
    // Again, because something may have changed.
    Q_INVOKABLE void repeat();
    // The same, without a pause and without taking away what is still there.
    Q_INVOKABLE void look();

Q_SIGNALS:
    void textChanged();
    void folderChanged();
    void limitChanged();
    void firstChanged();

private:
    void begin(bool isAnother);
    void setFirst(const QList<FileEntry> &entries);

    QString m_text;
    QUrl m_folder;
    int m_limit = 2000;
    bool m_isCut = false;
    QList<FileEntry> m_first;
    int m_round = 0; // What another one still sends does not count.
    QTimer m_pause;  // While the person writes.
    std::jthread m_work;
};

// The files that changed last, in the folders of the design. Nothing hidden, because programs write there.
class RecentFiles : public FileList
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int limit MEMBER m_limit NOTIFY limitChanged)

public:
    explicit RecentFiles(QObject *parent = nullptr);

    Q_INVOKABLE void look();

Q_SIGNALS:
    void limitChanged();

private:
    int m_limit = 5;
    int m_round = 0;
    std::jthread m_work;
};
} // namespace Orla
