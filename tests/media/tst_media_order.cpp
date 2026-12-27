#include "decoder.h"
#include "play_order.h"
#include "spectrum.h"

#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

using namespace Orla;
using namespace Qt::StringLiterals;

namespace
{
QUrl one(QChar name)
{
    return QUrl(u"file:///"_s + name);
}

QList<QUrl> some(const QString &names)
{
    QList<QUrl> result;
    for (const QChar name : names) {
        result.append(one(name));
    }
    return result;
}

// Always the first of the ones that are left.
PlayOrder firstOnes()
{
    return PlayOrder([](qsizetype) { return 0; });
}

std::vector<float> tone(double frequency, double strength = 1, int count = Spectrum::window)
{
    std::vector<float> result(static_cast<std::size_t>(count));
    for (std::size_t i = 0; i < result.size(); ++i) {
        const double turn = 2 * std::numbers::pi * frequency * static_cast<double>(i) / Spectrum::rate;
        result[i] = static_cast<float>(strength * std::sin(turn));
    }
    return result;
}
} // namespace

// Spec 0034: what plays after what, how the waves follow the sound, and what is asked of the decoder.
class MediaOrderTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void inTheOrderOfTheList()
    {
        PlayOrder order;
        const QList<QUrl> all = some(u"abc"_s);
        order.play(one(u'a'));
        QCOMPARE(order.next(all, false), one(u'b'));
        QCOMPARE(order.previous(all), one(u'c'));
        order.play(one(u'c'));
        QCOMPARE(order.next(all, false), QUrl());
        QCOMPARE(order.next(all, true), one(u'a'));
        // Asking does not move it.
        QCOMPARE(order.next(all, true), one(u'a'));
        // The list is another one now, and the current one is not in it.
        QCOMPARE(order.next(some(u"xy"_s), true), one(u'x'));
        QCOMPARE(order.previous(some(u"xy"_s)), one(u'y'));
        // Nothing to go to.
        QCOMPARE(order.next(some(u"c"_s), true), QUrl());
        QCOMPARE(order.next({}, true), QUrl());
        QCOMPARE(order.previous({}), QUrl());
    }

    // All of them play before one plays again, and the last one of a round counts as the first one of the next.
    void shuffled()
    {
        PlayOrder order;
        order.play(one(u'a'));
        order.setShuffled(true);
        const QList<QUrl> all = some(u"abcdefgh"_s);
        QUrl now = one(u'a');
        for (int round = 0; round < 20; ++round) {
            QSet<QUrl> played{now};
            while (played.size() < all.size()) {
                now = order.next(all, true);
                QVERIFY(all.contains(now));
                QVERIFY2(!played.contains(now), qPrintable(now.toString()));
                order.play(now);
                played.insert(now);
            }
        }
    }

    void shuffledGoesBack()
    {
        PlayOrder order = firstOnes();
        const QList<QUrl> all = some(u"abcd"_s);
        order.play(one(u'c'));
        order.setShuffled(true);
        QCOMPARE(order.previous(all), QUrl());
        for (const QChar name : u"abd"_s) {
            const QUrl next = order.next(all, false);
            QCOMPARE(next, one(name));
            order.play(next);
        }
        // Back through the ones that played, and then the same ones again.
        for (const QChar name : u"bac"_s) {
            const QUrl before = order.previous(all);
            QCOMPARE(before, one(name));
            order.play(before);
        }
        QCOMPARE(order.previous(all), QUrl());
        for (const QChar name : u"abd"_s) {
            const QUrl next = order.next(all, false);
            QCOMPARE(next, one(name));
            order.play(next);
        }
    }

    void shuffledWithoutTheOnesThatWentAway()
    {
        PlayOrder order = firstOnes();
        order.play(one(u'a'));
        order.setShuffled(true);
        for (const QChar name : u"bcd"_s) {
            order.play(order.next(some(u"abcd"_s), false));
            QCOMPARE(order.previous(some(QString(name))), QUrl());
        }
        const QUrl before = order.previous(some(u"abd"_s));
        QCOMPARE(before, one(u'b'));
        order.play(before);
        QCOMPARE(order.previous(some(u"abd"_s)), one(u'a'));
        QCOMPARE(order.next(some(u"abd"_s), false), one(u'd'));
        // Only one is left, and it is playing.
        QCOMPARE(order.next(some(u"b"_s), true), QUrl());
    }

    // Each wave answers to its own part of the sound.
    void wavesFollowTheSound_data()
    {
        QTest::addColumn<double>("frequency");
        QTest::addColumn<int>("wave");

        QTest::newRow("low") << 375. << 0;
        QTest::newRow("of a voice") << 1500. << 1;
        QTest::newRow("high") << 4300. << 2;
        QTest::newRow("very high") << 10500. << 3;
    }
    void wavesFollowTheSound()
    {
        QFETCH(const double, frequency);
        QFETCH(const int, wave);

        Spectrum spectrum;
        const std::vector<float> sound = tone(frequency);
        for (int i = 0; i < 60; ++i) {
            spectrum.hear(sound);
            spectrum.advance(1 / 60.);
        }
        const QVector4D strength = spectrum.strength();
        for (int i = 0; i < 4; ++i) {
            QVERIFY(strength[i] >= 0 && strength[i] <= 1);
            if (i != wave) {
                QVERIFY2(strength[wave] > 2 * strength[i],
                         qPrintable(u"%1: %2, %3: %4"_s.arg(wave).arg(strength[wave]).arg(i).arg(strength[i])));
            }
        }
    }

    void wavesRestInSilence()
    {
        Spectrum spectrum;
        spectrum.advance(1);
        QCOMPARE(spectrum.strength(), QVector4D());
        for (int i = 0; i < 30; ++i) {
            spectrum.hear(tone(375));
            spectrum.advance(1 / 60.);
        }
        QVERIFY(spectrum.strength().x() > .3);
        spectrum.silence();
        for (int i = 0; i < 120; ++i) {
            spectrum.advance(1 / 60.);
        }
        QVERIFY(spectrum.strength().x() < .001);
    }

    // The same on a monitor that draws half as often, or four times as much.
    void wavesDoNotDependOnTheMonitor()
    {
        const auto after = [](int rate) {
            Spectrum spectrum;
            for (int i = 0; i < rate; ++i) {
                spectrum.advance(1. / rate);
            }
            return spectrum.phase();
        };
        QVERIFY(qAbs(after(60) - .96) < .001);
        QVERIFY(qAbs(after(30) - after(60)) < .001);
        QVERIFY(qAbs(after(240) - after(60)) < .001);
        // Whoever was stopped for an hour does not jump.
        Spectrum spectrum;
        spectrum.advance(3600);
        QVERIFY(spectrum.phase() < .3);
        spectrum.advance(-5);
        QVERIFY(spectrum.phase() < .3);
    }

    void wavesTakeAnySound()
    {
        Spectrum spectrum;
        spectrum.hear({});
        spectrum.advance(.016);
        spectrum.hear(tone(375, 1, 5));
        spectrum.advance(.016);
        spectrum.hear(tone(375, 1000, 5000));
        for (int i = 0; i < 100; ++i) {
            spectrum.advance(.016);
        }
        QVERIFY(spectrum.strength().x() <= 1);
        // What is not a number stays out of it.
        spectrum.hear(std::vector<float>(10, std::nanf("")));
        spectrum.advance(.016);
        spectrum.hear(tone(375, 1, 1000));
        for (int i = 0; i < 100; ++i) {
            spectrum.advance(.016);
        }
        QVERIFY(spectrum.strength().x() > .1);
    }

    // The card that draws the screen helps, and only one kind of help is looked for.
    void helpOfTheCard_data()
    {
        QTest::addColumn<QStringList>("vendors"); // Of each card, with "*" for the one that the computer began with.
        QTest::addColumn<bool>("hasDriver");
        QTest::addColumn<QByteArray>("help");

        QTest::newRow("none") << QStringList() << false << "vaapi"_ba;
        QTest::newRow("one of NVIDIA") << QStringList{u"*0x10de"_s} << true << "cuda"_ba;
        QTest::newRow("one of NVIDIA with the free driver") << QStringList{u"*0x10de"_s} << false << "vaapi"_ba;
        QTest::newRow("a laptop with two") << QStringList{u"*0x8086"_s, u"0x10de"_s} << true << "vaapi"_ba;
        QTest::newRow("the second one draws") << QStringList{u"0x8086"_s, u"*0x10de"_s} << true << "cuda"_ba;
        QTest::newRow("AMD") << QStringList{u"*0x1002"_s} << false << "vaapi"_ba;
    }
    void helpOfTheCard()
    {
        QFETCH(const QStringList, vendors);
        QFETCH(const bool, hasDriver);
        QFETCH(const QByteArray, help);

        const QTemporaryDir root;
        const auto write = [&root](const QString &name, const QByteArray &text) {
            const QString path = root.filePath(name);
            QVERIFY(QDir().mkpath(QFileInfo(path).path()));
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly) && file.write(text) == text.size());
        };
        for (qsizetype i = 0; i < vendors.size(); ++i) {
            const QString card = u"sys/class/drm/card%1/device/"_s.arg(i);
            write(card + u"boot_vga"_s, vendors[i].startsWith(u'*') ? "1\n" : "0\n");
            write(card + u"vendor"_s, vendors[i].mid(vendors[i].startsWith(u'*') ? 1 : 0).toLatin1() + '\n');
        }
        if (hasDriver) {
            write(u"proc/driver/nvidia/version"_s, "NVRM\n");
        }
        QCOMPARE(decodingHelp(root.path()), help);
    }

    void wishesOfThePersonStay()
    {
        qputenv("QT_FFMPEG_DECODING_HW_DEVICE_TYPES", "vulkan");
        qunsetenv("QT_FFMPEG_PROTOCOL_WHITELIST");
        prepareDecoder();
        QCOMPARE(qgetenv("QT_FFMPEG_DECODING_HW_DEVICE_TYPES"), "vulkan"_ba);
        QCOMPARE(qgetenv("QT_FFMPEG_PROTOCOL_WHITELIST"), "file"_ba);
    }
};

QTEST_GUILESS_MAIN(MediaOrderTest)
#include "tst_media_order.moc"
