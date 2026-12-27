#include "sound_filter.h"

#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

using namespace Orla;
using namespace Qt::StringLiterals;

// How the program of the equalizer begins and ends, with one in its place that only writes what it is told. What the
// real one does to the sound is in test_sound_filter.py.
class FilterProgramTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_folder.isValid());
        qputenv("ORLA_TOLD_FILTER", QFile::encodeName(m_folder.filePath(u"told"_s)));
    }
    void init()
    {
        QFile::remove(m_folder.filePath(u"told"_s));
    }

    void onlyWhileItIsNeeded()
    {
        SoundFilter filter;
        set(filter, {0, 0, 0, 0, 0});
        filter.setProperty("available", true);
        QTest::qWait(200);
        QCOMPARE(told(), QStringList());
        set(filter, {1, 0, 0, 0, 0});
        QTRY_COMPARE(told(), QStringList({u"begins"_s, u"1 0 0 0 0 0"_s}));
        filter.setProperty("mono", true);
        QTRY_COMPARE(told().last(), u"1 0 0 0 0 1"_s);
        set(filter, {0, 0, 0, 0, 0});
        QTRY_COMPARE(told().last(), u"0 0 0 0 0 1"_s);
        filter.setProperty("mono", false);
        QTRY_COMPARE(told().last(), u"ends"_s);
    }

    // The person turns it off and on again before the first one is gone. The next one has to know what they chose.
    void onAgainAtOnce()
    {
        SoundFilter filter;
        filter.setProperty("available", true);
        for (int gain = 1; gain <= 5; ++gain) {
            set(filter, {gain, 0, 0, 0, 0});
            QTRY_COMPARE(told().value(told().size() - 1), u"%1 0 0 0 0 0"_s.arg(gain));
            set(filter, {0, 0, 0, 0, 0});
            set(filter, {gain, 1, 0, 0, 0});
            QTRY_COMPARE(told().value(told().size() - 1), u"%1 1 0 0 0 0"_s.arg(gain));
            QCOMPARE(told().count(u"begins"_s), gain + 1);
            QCOMPARE(told().count(u"ends"_s), gain);
        }
    }

private:
    static void set(SoundFilter &filter, const QList<int> &gains)
    {
        filter.setProperty("gains", QVariant::fromValue(gains));
    }
    [[nodiscard]] QStringList told() const
    {
        QFile file(m_folder.filePath(u"told"_s));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts)
                                              : QStringList();
    }

    QTemporaryDir m_folder;
};

QTEST_GUILESS_MAIN(FilterProgramTest)
#include "tst_filter_program.moc"
