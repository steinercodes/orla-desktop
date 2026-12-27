#include "picture.h"

#include <QDir>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointer>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QTest>

#include <cmath>

using namespace Qt::StringLiterals;

// Compares each control, in each state, with the same control of the prototype drawn by Firefox (make_reference.py).
class ControlsTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_measures = Picture::readJson(u"reference/controls.json"_s).object();
        QVERIFY(!m_measures.isEmpty());
        for (const char *theme : {"light", "dark"}) {
            const QImage image = Picture::readReference(u"controls-%1.png"_s.arg(QLatin1StringView(theme)));
            QVERIFY(!image.isNull());
            m_reference.insert(QString::fromLatin1(theme), image);
        }
        m_view.setInitialProperties({{u"cells"_s, Picture::readJson(u"cells.json"_s).array().toVariantList()}});
        m_view.setSource(QUrl::fromLocalFile(QStringLiteral(ORLA_VISUAL_DIR "/ControlSheet.qml")));
        QVERIFY2(m_view.errors().isEmpty(), "ControlSheet.qml does not load");
        m_view.setFlag(Qt::FramelessWindowHint);
        m_view.show();
        QVERIFY(QTest::qWaitForWindowActive(&m_view));
        m_theme = m_view.engine()->singletonInstance<QObject *>("Orla", "Theme");
        QVERIFY(m_theme);
        QVERIFY(m_theme->setProperty("motionRequested", false));
        m_output = QDir(QStringLiteral(ORLA_OUTPUT_DIR));
        QVERIFY(m_output.mkpath(u"."_s));
        QVERIFY2(m_view.rendererInterface()->graphicsApi() != QSGRendererInterface::Software,
                 "the shadows need a renderer with shaders: run this test with tests/support/run_in_session.py");
    }

    void geometryMatches_data()
    {
        QTest::addColumn<QString>("id");
        for (const QString &id : m_measures.keys()) {
            QTest::newRow(qPrintable(id)) << id;
        }
    }

    // Position and size of the control, up to one pixel.
    void geometryMatches()
    {
        QFETCH(QString, id);
        const QQuickItem *control = find(id);
        QVERIFY(control);
        const QJsonArray expected = m_measures.value(id).toObject().value("control"_L1).toArray();
        QRectF actual(control->position(), control->size());
        if (id.startsWith("sheet"_L1)) {
            actual.adjust(-6, 0, 6, 6); // The margins of .sheet.full, which its container gives.
        }
        if (id.startsWith("slider"_L1)) {
            actual.adjust(0, 1, 0, -1); // The extra area for the pointer.
        }
        const QByteArray message = QStringLiteral("%1 %2 %3 x %4, expected %5 %6 %7 x %8")
                                       .arg(actual.x())
                                       .arg(actual.y())
                                       .arg(actual.width())
                                       .arg(actual.height())
                                       .arg(expected[0].toDouble())
                                       .arg(expected[1].toDouble())
                                       .arg(expected[2].toDouble())
                                       .arg(expected[3].toDouble())
                                       .toUtf8();
        if (id.endsWith("/pressed"_L1) || id == "swatch/hover"_L1) {
            return; // It is drawn smaller or larger; the picture below compares it.
        }
        QVERIFY2(std::abs(actual.width() - expected[2].toDouble()) <= 1, message);
        QVERIFY2(std::abs(actual.height() - expected[3].toDouble()) <= 1, message);
    }

    void drawingMatches_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<QString>("theme");
        for (const QString &theme : {u"light"_s, u"dark"_s}) {
            for (const QString &id : m_measures.keys()) {
                QTest::addRow("%s, %s", qPrintable(id), qPrintable(theme)) << id << theme;
            }
        }
    }

    void drawingMatches()
    {
        QFETCH(QString, id);
        QFETCH(QString, theme);
        QVERIFY(m_theme->setProperty("dark", theme == "dark"_L1));
        const QRect cell = cellRect(id);
        const QImage actual = drawInState(id).copy(cell);
        const QImage expected = m_reference.value(theme).copy(cell).convertToFormat(actual.format());
        const QString name = u"%1-%2"_s.arg(QString(id).replace(u'/', u'-'), theme);
        actual.save(m_output.filePath(name + ".png"_L1));

        const QRect actualArea = Picture::drawnArea(actual);
        const QRect expectedArea = Picture::drawnArea(expected);
        const auto describe = [](const QRect &area) {
            return u"%1,%2 to %3,%4"_s.arg(area.left()).arg(area.top()).arg(area.right()).arg(area.bottom());
        };
        // Only where something is drawn: the empty part of the cell would hide a small mistake.
        const QRect drawn = actualArea.united(expectedArea);
        const double distance = Picture::difference(actual.copy(drawn), expected.copy(drawn));
        qInfo().noquote() << u"difference %1, drawn %2, expected %3"_s.arg(distance, 0, 'f', 2)
                                 .arg(describe(actualArea), describe(expectedArea));
        const QByteArray message = (describe(actualArea) + " instead of "_L1 + describe(expectedArea)).toUtf8();
        QVERIFY2(std::abs(actualArea.left() - expectedArea.left()) <= 1, message);
        QVERIFY2(std::abs(actualArea.right() - expectedArea.right()) <= 1, message);
        QVERIFY2(std::abs(actualArea.top() - expectedArea.top()) <= 1, message);
        QVERIFY2(std::abs(actualArea.bottom() - expectedArea.bottom()) <= 1, message);
        const bool blurred =
            id.endsWith("/pressed"_L1) || id == "swatch/hover"_L1 || id == "side-item/rest"_L1 || id == "keys/rest"_L1;
        QVERIFY2(distance <= (blurred ? largestBlurredDifference : largestDifference),
                 qPrintable(QString::number(distance)));
    }

    // RectangularShadow of Qt 6.12 loses 6.5 KiB each time that one is destroyed, so a change must reuse the same ones.
    void changesKeepTheShadows()
    {
        QQuickItem *control = find(u"segments/rest"_s);
        const auto choose = [control](int index) {
            control->setProperty("currentIndex", index);
            QTest::qWait(20);
        };
        const int initial = control->property("currentIndex").toInt();
        for (const int index : {0, 1, 2}) {
            choose(index);
        }
        const QList<QPointer<QQuickItem>> before = descendants(control);
        for (const bool dark : {true, false}) {
            QVERIFY(m_theme->setProperty("dark", dark));
            for (const int index : {0, 1, 2}) {
                choose(index);
            }
        }
        const QList<QPointer<QQuickItem>> after = descendants(control);
        choose(initial);
        QVERIFY(!before.contains(nullptr));
        QCOMPARE(after.size(), before.size());
    }

private:
    // Just beyond every value measured when the controls were approved, 3.76 and 6.74. A pressed control is drawn
    // slightly reduced, and a side item and keys at rest are almost only text: there, each program smooths the edges in
    // its own way.
    static constexpr double largestDifference = 4.0;
    static constexpr double largestBlurredDifference = 7.0;

    [[nodiscard]] QQuickItem *find(const QString &id) const
    {
        const QVariantMap controls = m_view.rootObject()->property("controls").value<QJSValue>().toVariant().toMap();
        return controls.value(id).value<QQuickItem *>();
    }

    [[nodiscard]] QRect cellRect(const QString &id) const
    {
        const QJsonArray cell = m_measures.value(id).toObject().value("cell"_L1).toArray();
        return {cell[0].toInt(), cell[1].toInt(), cell[2].toInt(), cell[3].toInt()};
    }

    // Puts the control in the state of its name with real pointer and keyboard events.
    QImage drawInState(const QString &id)
    {
        QQuickItem *control = find(id);
        const QVariant checked = control->property("checked");
        const QString state = id.section(u'/', 1);
        const QPoint empty(1200, 1380);
        QPointF target = control->boundingRect().center();
        if (id.startsWith("segments"_L1)) {
            target.setX(20); // The first option, like the reference.
        }
        const QPoint point = control->mapToScene(target).toPoint();
        m_view.contentItem()->forceActiveFocus();
        QTest::mouseMove(&m_view, state == "hover"_L1 || state == "pressed"_L1 ? point : empty);
        if (state == "pressed"_L1) {
            QTest::mousePress(&m_view, Qt::LeftButton, {}, point);
        }
        if (state == "focus"_L1) {
            focusByKeyboard(id);
        }
        const QImage image = m_view.grabWindow();
        if (state == "pressed"_L1) {
            // Outside, so that the release does not click.
            QTest::mouseMove(&m_view, empty);
            QTest::mouseRelease(&m_view, Qt::LeftButton, {}, empty);
            if (checked.isValid()) {
                control->setProperty("checked", checked); // A switch follows the pointer that leaves it.
            }
        }
        return image;
    }

    void focusByKeyboard(const QString &id)
    {
        QQuickItem *item = find(id);
        if (id.startsWith("segments"_L1)) {
            item = firstOption(item); // Like the reference.
            QVERIFY(item);
        }
        item->forceActiveFocus(Qt::TabFocusReason);
    }

    static QList<QPointer<QQuickItem>> descendants(const QQuickItem *parent)
    {
        QList<QPointer<QQuickItem>> result;
        for (QQuickItem *child : parent->childItems()) {
            result << child << descendants(child);
        }
        return result;
    }

    static QQuickItem *firstOption(const QQuickItem *parent)
    {
        for (QQuickItem *child : parent->childItems()) {
            if (child->property("modelData").isValid()) {
                return child;
            }
            if (QQuickItem *option = firstOption(child)) {
                return option;
            }
        }
        return nullptr;
    }

    QQuickView m_view;
    QObject *m_theme = nullptr;
    QJsonObject m_measures;
    QHash<QString, QImage> m_reference;
    QDir m_output;
};

QTEST_MAIN(ControlsTest)

#include "tst_controls.moc"
