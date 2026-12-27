#include "content_area.h"
#include "frame_colors.h"
#include "frame_layout.h"
#include "frame_preferences.h"
#include "frame_shadow.h"
#include "prototype_style.h"
#include "shared_shadows.h"

#include <QFile>
#include <QJSValue>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace Qt::StringLiterals;
using namespace Orla;

namespace
{
// NOLINTNEXTLINE(bugprone-throwing-static-initialization): without memory there is no test.
const QList<CaptionAction> allActions{CaptionAction::Minimize, CaptionAction::Maximize, CaptionAction::Close};
constexpr QSizeF windowSize{740, 460}; // referencias/32-app-terminal.jpg

Arrangement arrangementOf(const QString &side, const QString &style, const QString &title)
{
    Arrangement arrangement;
    arrangement.buttonSide = side;
    arrangement.buttonStyle = style;
    arrangement.titleAlignment = title;
    return arrangement;
}

double pixels(const QString &declaration, int part = 0)
{
    static const QRegularExpression separator(u"[ ,]+"_s);
    QString text = declaration.split(separator, Qt::SkipEmptyParts).value(part);
    return text.remove("px"_L1).toDouble();
}
} // namespace

// The frame of windows is drawn without QML: its values are compared with qml/Orla/Theme.qml and the prototype.
class FrameTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QFile file(QStringLiteral(ORLA_DESIGN_DIR "/orla-kit.css"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        m_style = std::make_unique<PrototypeStyle>(QString::fromUtf8(file.readAll()));
        m_theme = m_engine.singletonInstance<QObject *>("Orla", "Theme");
        QVERIFY(m_theme);
    }

    void colorsMatchTheTheme_data()
    {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<bool>("highContrast");
        QTest::addColumn<int>("glass");
        QTest::addColumn<bool>("canBlur");
        QTest::addColumn<QString>("accent");
        for (const bool dark : {false, true}) {
            const char *theme = dark ? "dark" : "light";
            for (const int glass : {0, 1, 62, 100}) {
                QTest::addRow("%s, glass %d", theme, glass) << dark << false << glass << true << u"mare"_s;
            }
            QTest::addRow("%s, no blur", theme) << dark << false << 62 << false << u"mare"_s;
            QTest::addRow("%s, contrast", theme) << dark << true << 62 << true << u"mare"_s;
            for (const char *accent : {"coral", "sol", "mata", "ceu", "ameixa", "#ffff00", "#000000", "#3b5cff"}) {
                QTest::addRow("%s, %s", theme, accent) << dark << false << 62 << true << QString::fromLatin1(accent);
            }
        }
    }

    void colorsMatchTheTheme()
    {
        QFETCH(bool, dark);
        QFETCH(bool, highContrast);
        QFETCH(int, glass);
        QFETCH(bool, canBlur);
        QFETCH(QString, accent);
        Appearance appearance;
        appearance.highContrast = highContrast;
        appearance.glass = glass;
        const bool custom = accent.startsWith(u'#');
        appearance.accent = custom ? u"custom"_s : accent;
        if (custom) {
            appearance.customAccent = QColor(accent);
        }
        set("dark", dark);
        set("highContrast", highContrast);
        set("glassAmount", glass);
        set("blurAvailable", canBlur);
        set("accentId", appearance.accent);
        set("customAccent", appearance.customAccent);

        const FrameColors active = frameColors(appearance, dark, true, canBlur);
        const FrameColors inactive = frameColors(appearance, dark, false, canBlur);
        compare("frame", active.frame);
        compare("inactiveFrame", inactive.frame);
        const QList<std::pair<const char *, QColor>> tokens{
            {"edge", active.edge},           {"rim", active.rim},
            {"line", active.line},           {"ink", active.ink},
            {"ink2", active.ink2},           {"ink3", active.ink3},
            {"frameInk3", active.frameInk3}, {"fill", active.fill},
            {"fill2", active.fill2},         {"danger", active.danger},
            {"dangerInk", active.dangerInk}, {"accent", active.accent},
            {"accentInk", active.accentInk},
        };
        for (const auto &[token, color] : tokens) {
            compare(token, color);
        }
    }

    void shadowsMatchTheTheme()
    {
        for (const bool dark : {false, true}) {
            set("dark", dark);
            for (const bool active : {false, true}) {
                const QVariantList expected =
                    m_theme->property(active ? "shadow3" : "shadow2").value<QJSValue>().toVariant().toList();
                const QList<ShadowLayer> layers = shadowLayers(dark, active);
                QCOMPARE(layers.size(), expected.size());
                for (qsizetype i = 0; i < layers.size(); ++i) {
                    const QVariantMap layer = expected[i].toMap();
                    QCOMPARE(layers[i].offset, layer.value(u"y"_s).toInt());
                    QCOMPARE(layers[i].blur, layer.value(u"blur"_s).toInt());
                    QCOMPARE(layers[i].color.rgba(), layer.value(u"color"_s).value<QColor>().rgba());
                }
            }
        }
    }

    // Written out for the window of the approved picture.
    void capsuleIsWhereTheApprovedPictureHasIt()
    {
        const FrameLayout layout = frameLayout(windowSize, {}, allActions);
        QCOMPARE(frameBorders(), QMarginsF(6, 42, 6, 6));
        QCOMPARE(layout.icon, QRectF(13, 10.5, 21, 21));
        QCOMPARE(layout.capsule, QRectF(635, 7, 98, 28));
        QCOMPARE(layout.caption, QRectF(43, 0, 583, 42));
        QCOMPARE(drawn(layout), (QList<QRectF>{{637, 9, 30, 24}, {669, 9, 30, 24}, {701, 9, 30, 24}}));
        QCOMPARE(actions(layout), allActions);
    }

    void capsuleOnTheLeft()
    {
        const FrameLayout layout =
            frameLayout(windowSize, arrangementOf(u"left"_s, u"capsule"_s, u"left"_s), allActions);
        QCOMPARE(layout.capsule, QRectF(7, 7, 98, 28));
        QCOMPARE(layout.icon, QRectF(114, 10.5, 21, 21));
        QCOMPARE(layout.caption, QRectF(144, 0, 583, 42));
        QCOMPARE(actions(layout), (QList{CaptionAction::Close, CaptionAction::Minimize, CaptionAction::Maximize}));
    }

    void centeredTitleHasNoIcon()
    {
        const FrameLayout layout =
            frameLayout(windowSize, arrangementOf(u"right"_s, u"capsule"_s, u"center"_s), allActions);
        QVERIFY(layout.icon.isEmpty());
        QCOMPARE(layout.caption, QRectF(13, 0, 613, 42));
    }

    void flatButtonsReachTheCorner()
    {
        FrameLayout layout = frameLayout(windowSize, arrangementOf(u"right"_s, u"flat"_s, u"left"_s), allActions);
        QCOMPARE(drawn(layout), (QList<QRectF>{{608, 0, 44, 42}, {652, 0, 44, 42}, {696, 0, 44, 42}}));
        QCOMPARE(layout.caption.right(), 599.);
        layout = frameLayout(windowSize, arrangementOf(u"left"_s, u"flat"_s, u"left"_s), allActions);
        QCOMPARE(drawn(layout), (QList<QRectF>{{0, 0, 44, 42}, {44, 0, 44, 42}, {88, 0, 44, 42}}));
        QCOMPARE(actions(layout).first(), CaptionAction::Close);
        QCOMPARE(layout.icon.left(), 141.);
    }

    void discsHaveRoomForThePointer()
    {
        const FrameLayout layout =
            frameLayout(windowSize, arrangementOf(u"left"_s, u"discs"_s, u"center"_s), allActions);
        QCOMPARE(drawn(layout), (QList<QRectF>{{13, 13, 16, 16}, {38, 13, 16, 16}, {63, 13, 16, 16}}));
        QCOMPARE(layout.buttons.first().area, QRectF(9, 4, 24, 34));
        for (qsizetype i = 1; i < layout.buttons.size(); ++i) {
            QVERIFY(!layout.buttons[i].area.intersects(layout.buttons[i - 1].area));
        }
        QCOMPARE(layout.caption, QRectF(94, 0, 633, 42));
    }

    void measuresMatchTheStyleSheet()
    {
        const auto value = [this](const char *selector, const char *property, int part = 0) {
            return pixels(m_style->declaration(QString::fromLatin1(selector), QString::fromLatin1(property)), part);
        };
        QCOMPARE(titleHeight, value(".win .wh", "height"));
        QCOMPARE(frameWidth, value(".sheet.full", "margin", 1));
        QCOMPARE(capsuleRadius, value(".caps", "border-radius"));
        const FrameLayout capsule = frameLayout(windowSize, {}, allActions);
        QCOMPARE(capsule.icon.left(), value(".win .wh", "padding", 3));
        QCOMPARE(windowSize.width() - capsule.capsule.right(), value(".win .wh", "padding", 1));
        QCOMPARE(capsule.caption.left() - capsule.icon.right(), value(".win .wh", "gap"));
        QCOMPARE(capsule.buttons[0].drawn.width(), value(".caps button", "width"));
        QCOMPARE(capsule.buttons[0].drawn.height(), value(".caps button", "height"));
        QCOMPARE(capsule.buttons[1].drawn.left() - capsule.buttons[0].drawn.right(), value(".caps", "gap"));
        QCOMPARE(capsule.buttons[0].drawn.left() - capsule.capsule.left(), value(".caps", "padding"));
        QCOMPARE(buttonRadius({}), value(".caps button", "border-radius"));

        const Arrangement flat = arrangementOf(u"right"_s, u"flat"_s, u"left"_s);
        QCOMPARE(frameLayout(windowSize, flat, allActions).buttons[0].drawn.width(),
                 value(":root[data-ctls=flat] .win .caps button", "width"));
        QCOMPARE(buttonRadius(flat), value(":root[data-ctls=flat] .win .caps button", "border-radius"));

        const Arrangement discs = arrangementOf(u"right"_s, u"discs"_s, u"left"_s);
        const FrameLayout round = frameLayout(windowSize, discs, allActions);
        const char *button = ":root[data-ctls=discs] .win .caps button";
        QCOMPARE(round.buttons[0].drawn.size(), QSizeF(value(button, "width"), value(button, "height")));
        QCOMPARE(buttonRadius(discs), value(button, "border-radius"));
        QCOMPARE(round.buttons[1].drawn.left() - round.buttons[0].drawn.right(),
                 value(":root[data-ctls=discs] .win .caps", "gap"));
        QCOMPARE(round.buttons[0].drawn.left() - round.capsule.left(),
                 value(":root[data-ctls=discs] .win .caps", "padding", 1));
        const char *reach = ":root[data-ctls=discs] .win .caps button::before";
        QCOMPARE(round.buttons[0].area.top() - round.buttons[0].drawn.top(), value(reach, "inset"));
        QCOMPARE(round.buttons[0].area.left() - round.buttons[0].drawn.left(), value(reach, "inset", 1));
    }

    void onlyTheButtonsThatTheWindowHas()
    {
        const FrameLayout dialog = frameLayout(windowSize, {}, {CaptionAction::Close});
        QCOMPARE(dialog.capsule, QRectF(699, 7, 34, 28));
        QCOMPARE(drawn(dialog), QList<QRectF>{QRectF(701, 9, 30, 24)});
        const FrameLayout none = frameLayout(windowSize, {}, {});
        QVERIFY(none.buttons.isEmpty() && none.capsule.isEmpty());
    }

    void smallWindowsKeepTheirButtons()
    {
        for (const char *side : {"left", "right"}) {
            const FrameLayout layout =
                frameLayout({120, 80}, arrangementOf(QString::fromLatin1(side), u"capsule"_s, u"left"_s), allActions);
            QVERIFY(layout.icon.isEmpty());
            QCOMPARE(layout.caption.width(), 0.);
            QVERIFY(layout.capsule.left() >= 0 && layout.capsule.right() <= 120);
        }
    }

    void edgesLieOnDevicePixels_data()
    {
        QTest::addColumn<QSizeF>("size");
        QTest::addColumn<qreal>("scale");
        QTest::addColumn<QRectF>("frame");
        QTest::addColumn<QRectF>("content");
        QTest::addColumn<qreal>("line");
        // Expected values in device pixels.
        QTest::newRow("100%") << windowSize << 1.0 << QRectF(0, 0, 740, 460) << QRectF(6, 42, 728, 412) << 1.0;
        QTest::newRow("125%") << windowSize << 1.25 << QRectF(0, 0, 925, 575) << QRectF(8, 53, 910, 515) << 1.0;
        QTest::newRow("125%, odd size") << QSizeF(742, 461) << 1.25 << QRectF(0, 0, 928, 576) << QRectF(8, 53, 913, 516)
                                        << 1.0;
        QTest::newRow("150%") << windowSize << 1.5 << QRectF(0, 0, 1110, 690) << QRectF(9, 63, 1092, 618) << 1.0;
        QTest::newRow("200%") << windowSize << 2.0 << QRectF(0, 0, 1480, 920) << QRectF(12, 84, 1456, 824) << 2.0;
    }

    void edgesLieOnDevicePixels()
    {
        QFETCH(QSizeF, size);
        QFETCH(qreal, scale);
        QFETCH(QRectF, frame);
        QFETCH(QRectF, content);
        QFETCH(qreal, line);
        const FrameEdges edges = frameEdges(size, scale);
        const auto device = [scale](const QRectF &area) { return QRectF(area.topLeft() * scale, area.size() * scale); };
        QCOMPARE(device(edges.frame), frame);
        QCOMPARE(device(edges.content), content);
        QCOMPARE(edges.line * scale, line);
        QCOMPARE(lineWidth(scale), static_cast<float>(line)); // Of the effect for the corners.
    }

    void shadowIsANinePatch_data()
    {
        QTest::addColumn<bool>("active");
        QTest::addColumn<int>("radius");
        for (const bool active : {false, true}) {
            for (const int radius : {0, 16, 24}) {
                QTest::addRow("%s, %d", active ? "active" : "inactive", radius) << active << radius;
            }
        }
    }

    void shadowIsANinePatch()
    {
        QFETCH(bool, active);
        QFETCH(int, radius);
        const FrameShadow shadow = frameShadow(shadowLayers(false, active), QColor(16, 45, 52, 26), radius);
        const QRect window = shadow.image.rect().marginsRemoved(shadow.padding.toMargins());
        const auto alpha = [&shadow](int x, int y) { return shadow.image.pixelColor(x, y).alpha(); };
        QVERIFY(QRectF(window).contains(shadow.stretchable));
        // Nothing under the window, which is translucent.
        QCOMPARE(alpha(window.center().x(), window.center().y()), 0);
        QCOMPARE(alpha(window.center().x(), window.top()), 0);
        QCOMPARE(alpha(window.left() + 8, window.top() + 8), 0);
        QCOMPARE(alpha(window.left(), window.top()) > 0, radius > 0);
        // It ends before the image does, and is stronger below.
        const int middle = window.center().x();
        QVERIFY(alpha(middle, 0) <= 1 && alpha(0, window.center().y()) <= 1);
        QVERIFY(alpha(middle, window.bottom() + 12) > alpha(middle, window.top() - 12));
        // Stretching repeats the middle, so the colors beside it are the same.
        for (const int y : {window.top() - 5, window.bottom() + 5}) {
            QVERIFY(std::abs(alpha(middle, y) - alpha(middle + 8, y)) <= 1);
        }
    }

    // Only one window is the active one. Between two of them, none has its shadow, which takes long to draw.
    void shadowsWaitForTheNextWindow()
    {
        SharedShadows shadows;
        const QColor rim(16, 45, 52, 26);
        const std::weak_ptr active = shadows.get(false, true, rim, 16);
        const std::weak_ptr inactive = shadows.get(false, false, rim, 16);
        QVERIFY(!active.expired() && !inactive.expired());
        QVERIFY(active.lock() != inactive.lock());
        QCOMPARE(shadows.get(false, true, rim, 16), active.lock());
        // Those of another appearance do not add up.
        for (const auto &[dark, other, radius] :
             {std::tuple(true, rim, 16), std::tuple(false, rim, 24), std::tuple(false, QColor(Qt::black), 24)}) {
            const std::weak_ptr before = shadows.get(false, true, rim, 16);
            const auto after = shadows.get(dark, true, other, radius);
            QVERIFY(before.expired());
            QCOMPARE(shadows.get(dark, true, other, radius), after);
        }
    }

    void contentIsFoundInTheImage_data()
    {
        QTest::addColumn<QRectF>("image");
        QTest::addColumn<QPointF>("window");
        QTest::addColumn<qreal>("scale");
        QTest::addColumn<QVector4D>("expected");
        QTest::newRow("100%") << QRectF(170, 71, 980, 700) << QPointF(290, 163) << 1.0 << QVector4D(126, 154, 854, 566);
        QTest::newRow("150%") << QRectF(170, 71, 980, 700) << QPointF(290, 163) << 1.5
                              << QVector4D(189, 231, 1281, 849);
        // KWin rounds the window and the content in it to device pixels one after the other.
        QTest::newRow("125%, on a pixel")
            << QRectF(-20, -12, 980, 700) << QPointF(100, 80) << 1.25 << QVector4D(158, 192, 1068, 707);
        QTest::newRow("125%, between pixels")
            << QRectF(-19.2, -12, 980, 700) << QPointF(101, 80) << 1.25 << QVector4D(158, 192, 1068, 707);
    }

    void contentIsFoundInTheImage()
    {
        QFETCH(QRectF, image);
        QFETCH(QPointF, window);
        QFETCH(qreal, scale);
        QFETCH(QVector4D, expected);
        QCOMPARE(contentInImage(image, window, {6, 42, 728, 412}, scale), expected);
    }

    void preferencesFollowTheFileAndNeverWriteIt()
    {
        const QString path = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/orlarc"_L1;
        const std::shared_ptr<FramePreferences> preferences = FramePreferences::shared();
        QCOMPARE(FramePreferences::shared(), preferences);
        QCOMPARE(preferences->appearance(), Appearance());
        QCOMPARE(preferences->arrangement(), Arrangement());
        QVERIFY(!QFile::exists(path));

        QSignalSpy changed(preferences.get(), &FramePreferences::changed);
        // As the shell does it, from another program.
        KConfig other(u"orlarc"_s, KConfig::NoGlobals);
        other.group(u"Desktop"_s).writeEntry("ButtonStyle", "discs", KConfigBase::Notify);
        QVERIFY(other.syncNow());
        QTRY_COMPARE(changed.size(), 1);
        QCOMPARE(preferences->arrangement().buttonStyle, u"discs"_s);
        other.group(u"Appearance"_s).writeEntry("WindowRadius", "24", KConfigBase::Notify);
        QVERIFY(other.syncNow());
        QTRY_COMPARE(changed.size(), 2);
        QCOMPARE(preferences->appearance().windowRadius, 24);
        // A damaged one is the default, and what the frame does not use does not repaint it twice.
        other.group(u"Appearance"_s).writeEntry("WindowRadius", "wide", KConfigBase::Notify);
        QVERIFY(other.syncNow());
        QTRY_COMPARE(preferences->appearance().windowRadius, 16);
    }

private:
    static QList<QRectF> drawn(const FrameLayout &layout)
    {
        QList<QRectF> places;
        for (const CaptionPlace &place : layout.buttons) {
            places.append(place.drawn);
        }
        return places;
    }

    static QList<CaptionAction> actions(const FrameLayout &layout)
    {
        QList<CaptionAction> order;
        for (const CaptionPlace &place : layout.buttons) {
            order.append(place.action);
        }
        return order;
    }

    void set(const char *property, const QVariant &value)
    {
        QVERIFY2(m_theme->setProperty(property, value), property);
    }

    void compare(const char *token, const QColor &color)
    {
        const auto expected = m_theme->property(token).value<QColor>();
        QVERIFY2(expected.isValid(), token);
        QVERIFY2(color.rgba() == expected.rgba(),
                 qPrintable(u"%1: %2, not %3"_s.arg(QString::fromLatin1(token), color.name(QColor::HexArgb),
                                                    expected.name(QColor::HexArgb))));
    }

    QQmlEngine m_engine;
    QObject *m_theme = nullptr;
    std::unique_ptr<PrototypeStyle> m_style;
};

int main(int argc, char *argv[])
{
    const QTemporaryDir home;
    qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
    const QGuiApplication application(argc, argv);
    FrameTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_frame.moc"
