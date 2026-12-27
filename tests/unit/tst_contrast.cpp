#include <QColor>
#include <QImage>
#include <QJSValue>
#include <QQmlEngine>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Qt::StringLiterals;

namespace
{
double linear(double channel)
{
    return channel <= .03928 ? channel / 12.92 : std::pow((channel + .055) / 1.055, 2.4);
}

double luminance(const QColor &color)
{
    return .2126 * linear(color.redF()) + .7152 * linear(color.greenF()) + .0722 * linear(color.blueF());
}

// WCAG 2.2, contrast ratio.
double contrast(const QColor &first, const QColor &second)
{
    const auto [low, high] = std::minmax({luminance(first), luminance(second)});
    return (high + .05) / (low + .05);
}

QColor over(const QColor &top, const QColor &bottom)
{
    const float alpha = top.alphaF();
    const auto mix = [alpha](float a, float b) { return a * alpha + b * (1 - alpha); };
    return QColor::fromRgbF(mix(top.redF(), bottom.redF()), mix(top.greenF(), bottom.greenF()),
                            mix(top.blueF(), bottom.blueF()));
}
} // namespace

// Every combination of text or symbol and background that the common controls draw, in both themes, with the six
// accents and in high contrast. The backgrounds are opaque: over glass it depends on what is behind (stage 3).
class ContrastTest : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_engine = std::make_unique<QQmlEngine>();
        m_theme = m_engine->singletonInstance<QObject *>("Orla", "Theme");
        QVERIFY(m_theme);
    }

    void pairIsReadable_data()
    {
        QTest::addColumn<QString>("ink");
        QTest::addColumn<QStringList>("layers"); // From the bottom.
        QTest::addColumn<double>("least");

        const double text = 4.5;
        const double symbol = 3;
        const auto row = [](const char *name, const char *ink, const QStringList &layers, double least) {
            QTest::newRow(name) << QString::fromLatin1(ink) << layers << least;
        };
        row("button", "ink", {u"sheet"_s, u"fill"_s}, text);
        row("button, hovered", "ink", {u"sheet"_s, u"fill2"_s}, text);
        row("button on the frame, hovered", "ink", {u"solidFrame"_s, u"fill2"_s}, text);
        row("danger button", "danger", {u"sheet"_s, u"fill"_s}, text);
        row("danger button, hovered", "danger", {u"sheet"_s, u"dangerFill"_s}, text);
        row("danger button in a dialog, hovered", "danger", {u"raised"_s, u"dangerFill"_s}, text);
        row("primary button", "accentInk", {u"accent"_s}, text);
        row("primary button, hovered", "accentInk", {u"litAccent"_s}, text);
        row("primary danger button", "dangerInk", {u"danger"_s}, text);
        row("primary danger button, hovered", "dangerInk", {u"litDanger"_s}, text);
        row("icon button", "ink2", {u"sheet"_s}, symbol);
        row("icon button, on", "accent", {u"sheet"_s, u"selection"_s}, symbol);
        row("icon button on the frame, on", "accent", {u"solidFrame"_s, u"selection"_s}, symbol);
        row("field", "ink", {u"sheet"_s, u"fill"_s}, text);
        row("field, placeholder", "ink3", {u"sheet"_s, u"fill"_s}, text);
        row("field, placeholder with focus", "ink3", {u"raised"_s}, text);
        row("field on the frame, placeholder", "frameInk3", {u"solidFrame"_s, u"fill"_s}, text);
        row("field in a dialog, placeholder", "ink3", {u"raised"_s, u"fill"_s}, text);
        row("field, selected text", "accentInk", {u"accent"_s}, text);
        row("field, error", "danger", {u"sheet"_s}, text);
        row("field on the frame, error", "danger", {u"solidFrame"_s}, text);
        row("switch, on", "accent", {u"sheet"_s, u"fill"_s}, symbol);
        row("switch, knob when on", "accentInk", {u"accent"_s}, symbol);
        row("slider", "accent", {u"sheet"_s, u"fill"_s}, symbol);
        row("segments", "ink2", {u"sheet"_s, u"fill"_s}, text);
        row("segments in a group", "ink2", {u"sheet"_s, u"fill"_s, u"fill"_s}, text);
        row("segments, current", "ink", {u"raised"_s}, text);
        row("side item", "ink2", {u"solidFrame"_s}, text);
        row("side item, hovered", "ink", {u"solidFrame"_s, u"fill"_s}, text);
        row("side item, current", "ink", {u"solidFrame"_s, u"selection"_s}, text);
        row("side item, symbol of the current", "accent", {u"solidFrame"_s, u"selection"_s}, symbol);
        row("settings row", "ink", {u"sheet"_s, u"fill"_s}, text);
        row("settings row, note", "ink3", {u"sheet"_s, u"fill"_s}, text);
        row("focus ring", "accent", {u"sheet"_s}, symbol);
        row("focus ring on the frame", "accent", {u"solidFrame"_s}, symbol);
    }

    void pairIsReadable()
    {
        QFETCH(QString, ink);
        QFETCH(QStringList, layers);
        QFETCH(double, least);
        forEachAppearance([&](const QString &appearance) {
            const double ratio = contrast(color(ink), stack(layers));
            QVERIFY2(ratio >= least, qPrintable(u"%1: %2:1"_s.arg(appearance).arg(ratio, 0, 'f', 2)));
        });
    }

    void outlineIsVisibleInHighContrast_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<QStringList>("layers");
        QTest::newRow("button and field") << u"controlLine"_s << QStringList{u"sheet"_s, u"fill"_s};
        QTest::newRow("on the frame") << u"controlLine"_s << QStringList{u"frameBase"_s, u"fill"_s};
        QTest::newRow("in a dialog") << u"controlLine"_s << QStringList{u"raised"_s, u"fill"_s};
        QTest::newRow("current segment") << u"controlLine"_s << QStringList{u"raised"_s};
        QTest::newRow("switch, off") << u"line2"_s << QStringList{u"sheet"_s, u"fill2"_s};
    }

    // Against what is around the control, and not only against its own fill.
    void outlineIsVisibleInHighContrast()
    {
        QFETCH(QString, line);
        QFETCH(QStringList, layers);
        for (const bool dark : {false, true}) {
            m_theme->setProperty("highContrast", true);
            m_theme->setProperty("dark", dark);
            const double ratio = contrast(over(color(line), stack(layers)), stack({layers.first()}));
            QVERIFY2(ratio >= 3, qPrintable(u"%1: %2:1"_s.arg(dark ? u"dark"_s : u"light"_s).arg(ratio, 0, 'f', 2)));
        }
    }

    // Spec 0015, R12: the white text of the overview, over the brightest part of each blurred wallpaper.
    void overviewIsReadable_data()
    {
        QTest::addColumn<QString>("picture");
        for (const char *name : {"orla", "dunas", "serra", "corrente", "salinas"}) {
            QTest::newRow(name) << QString::fromLatin1(name);
        }
    }
    void overviewIsReadable()
    {
        QFETCH(const QString, picture);
        const auto shade = [this](const char *token) {
            return m_theme->property(token)
                .value<QJSValue>()
                .property(0)
                .property(u"color"_s)
                .toVariant()
                .value<QColor>();
        };
        QCOMPARE(m_theme->property("overviewBlur").toInt(), 16);
        forEachAppearance([&](const QString &appearance) {
            const bool dark = m_theme->property("dark").toBool();
            const QImage image(QStringLiteral(ORLA_DESIGN_DIR "/img/") + picture + (dark ? "-d.jpg"_L1 : "-l.jpg"_L1));
            QVERIFY(!image.isNull());
            // As it is on a screen of 1440 pixels, one pixel for each deviation of the blur.
            const QImage blurred = image.scaledToWidth(1440 / 16, Qt::SmoothTransformation);
            QColor brightest = Qt::black;
            for (int y = 0; y < blurred.height(); ++y) {
                for (int x = 0; x < blurred.width(); ++x) {
                    if (luminance(blurred.pixelColor(x, y)) > luminance(brightest)) {
                        brightest = blurred.pixelColor(x, y);
                    }
                }
            }
            const QColor behind = over(color(u"overviewVeil"_s), brightest);
            const auto check = [&](const char *name, const char *token, const QColor &below) {
                const double ratio = contrast(color(u"overviewInk"_s), over(shade(token), below));
                QVERIFY2(
                    ratio >= 4.5,
                    qPrintable(u"%1, %2: %3:1"_s.arg(appearance, QString::fromLatin1(name)).arg(ratio, 0, 'f', 2)));
            };
            check("title of a window", "textShade", behind);
            check("name with the pointer over it", "textShadeOverFill", over(color(u"overviewNameFill"_s), behind));
            check("new desktop", "textShadeOverFill", over(color(u"overviewAddFill"_s), behind));
            check("new desktop with the pointer over it", "textShadeOverFill",
                  over(color(u"overviewAddLitFill"_s), behind));
        });
    }

private:
    template <typename Check>
    void forEachAppearance(const Check &check)
    {
        for (const bool dark : {false, true}) {
            for (const bool highContrast : {false, true}) {
                for (const char *accent : {"mare", "coral", "sol", "mata", "ceu", "ameixa"}) {
                    m_theme->setProperty("dark", dark);
                    m_theme->setProperty("highContrast", highContrast);
                    m_theme->setProperty("accentId", QString::fromLatin1(accent));
                    check(u"%1%2, %3"_s.arg(dark ? u"dark"_s : u"light"_s,
                                            highContrast ? u", high contrast"_s : QString(),
                                            QString::fromLatin1(accent)));
                }
            }
        }
    }

    [[nodiscard]] QColor color(const QString &token) const
    {
        const auto result = m_theme->property(qPrintable(token)).value<QColor>();
        if (!result.isValid()) {
            qFatal("Theme has no color %s", qPrintable(token));
        }
        return result;
    }

    [[nodiscard]] QColor stack(const QStringList &layers) const
    {
        QColor result = color(layers.first());
        for (const QString &layer : layers.sliced(1)) {
            result = over(color(layer), result);
        }
        return result;
    }

    std::unique_ptr<QQmlEngine> m_engine;
    QObject *m_theme = nullptr;
};

QTEST_MAIN(ContrastTest)

#include "tst_contrast.moc"
