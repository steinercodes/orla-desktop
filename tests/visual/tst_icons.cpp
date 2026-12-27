#include "picture.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonObject>
#include <QQuickView>
#include <QTest>

#include <cmath>

using namespace Qt::StringLiterals;

// Compares the application icons, the line symbols and the outlines with the ones drawn by Firefox (make_reference.py),
// in the scale of the screen where the test runs.
class IconsTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_cells = Picture::readJson(u"reference/icons.json"_s).object();
        QVERIFY(!m_cells.isEmpty());
        QQuickView view;
        view.setInitialProperties({{u"cells"_s, m_cells.toVariantMap()}});
        view.setSource(QUrl::fromLocalFile(QStringLiteral(ORLA_VISUAL_DIR "/IconSheet.qml")));
        QVERIFY2(view.errors().isEmpty(), "IconSheet.qml does not load");
        view.setFlag(Qt::FramelessWindowHint);
        view.show();
        QVERIFY(QTest::qWaitForWindowActive(&view));
        const int percent = qEnvironmentVariableIntValue("ORLA_SCALE");
        m_scale = percent / 100.0;
        QTRY_COMPARE(view.effectiveDevicePixelRatio(), m_scale);
        QTest::qWait(200);
        m_actual = view.grabWindow().convertToFormat(QImage::Format_RGB32);
        m_actual.setDevicePixelRatio(1);
        const QDir output(QStringLiteral(ORLA_OUTPUT_DIR));
        QVERIFY(output.mkpath(u"."_s));
        m_actual.save(output.filePath(u"icons-%1.png"_s.arg(percent)));
        m_expected = Picture::readReference(u"icons-%1.png"_s.arg(percent));
        QCOMPARE(m_actual.size(), m_expected.size());
    }

    void drawingMatches_data()
    {
        QTest::addColumn<QString>("id");
        for (const QString &id : m_cells.keys()) {
            QTest::newRow(qPrintable(id)) << id;
        }
    }

    void drawingMatches()
    {
        QFETCH(QString, id);
        const QJsonArray cell = m_cells.value(id).toArray();
        const QRect place = QRectF(cell[0].toDouble() * m_scale, cell[1].toDouble() * m_scale,
                                   cell[2].toDouble() * m_scale, cell[3].toDouble() * m_scale)
                                .toRect();
        const QImage actual = m_actual.copy(place);
        const QImage expected = m_expected.copy(place);
        const double distance = Picture::difference(actual, expected);
        const double ink = 100.0 * Picture::strongestInk(actual) / Picture::strongestInk(expected);
        qInfo().noquote() << u"difference %1, ink %2%"_s.arg(distance, 0, 'f', 2).arg(ink, 0, 'f', 0);

        const QRect actualArea = Picture::drawnArea(actual);
        const QRect expectedArea = Picture::drawnArea(expected);
        for (const auto &[first, second] : {std::pair(actualArea.topLeft(), expectedArea.topLeft()),
                                            std::pair(actualArea.bottomRight(), expectedArea.bottomRight())}) {
            QVERIFY2(
                (first - second).manhattanLength() <= 2 && std::abs(first.x() - second.x()) <= 1 &&
                    std::abs(first.y() - second.y()) <= 1,
                qPrintable(u"%1,%2 instead of %3,%4"_s.arg(first.x()).arg(first.y()).arg(second.x()).arg(second.y())));
        }
        const double limit = id.startsWith("icon/"_L1) ? largestIconDifference : largestLineDifference;
        QVERIFY2(distance <= limit, qPrintable(QString::number(distance)));
        QVERIFY2(ink >= leastInk, qPrintable(QString::number(ink))); // A soft line spreads its color over more pixels.
    }

private:
    // Just beyond every value measured when the icons were approved.
    static constexpr double largestIconDifference = 1.2;
    static constexpr double largestLineDifference = 3.0;
    static constexpr double leastInk = 85;

    QJsonObject m_cells;
    QImage m_actual;
    QImage m_expected;
    double m_scale = 1;
};

QTEST_MAIN(IconsTest)

#include "tst_icons.moc"
