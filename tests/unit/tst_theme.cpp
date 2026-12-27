#include "prototype_style.h"

#include <QFile>
#include <QJSValue>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Qt::StringLiterals;

namespace
{
QString readDesignFile(const QString &name)
{
    QFile file(QStringLiteral(ORLA_DESIGN_DIR "/") + name);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

struct Accent {
    QColor light;
    QColor dark;
    QColor ink;
};

double linear(double channel)
{
    return channel <= .03928 ? channel / 12.92 : std::pow((channel + .055) / 1.055, 2.4);
}

double luminance(const QColor &color)
{
    return .2126 * linear(color.redF()) + .7152 * linear(color.greenF()) + .0722 * linear(color.blueF());
}

double contrast(const QColor &first, const QColor &second)
{
    const auto [low, high] = std::minmax({luminance(first), luminance(second)});
    return (high + .05) / (low + .05);
}
} // namespace

// Compares qml/Orla/Theme.qml with the frozen prototype, which is the only source of its values.
class ThemeTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_style = std::make_unique<PrototypeStyle>(readDesignFile(u"orla-kit.css"_s));
        m_script = readDesignFile(u"orla-core.js"_s);
        QVERIFY(!m_script.isEmpty());

        static const QRegularExpression entry(
            u"(\\w+): \\{ name: '[^']+', l: '(#\\w{6})', d: '(#\\w{6})', on: '(#\\w{6})' \\}"_s);
        for (const auto &match : entry.globalMatch(m_script)) {
            m_accents.insert(match.captured(1),
                             {QColor(match.captured(2)), QColor(match.captured(3)), QColor(match.captured(4))});
        }
        QCOMPARE(m_accents.size(), 6);
    }

    void init()
    {
        m_engine = std::make_unique<QQmlEngine>();
        m_theme = m_engine->singletonInstance<QObject *>("Orla", "Theme");
        QVERIFY(m_theme);
    }

    void colorMatchesTheStyleSheet_data()
    {
        QTest::addColumn<QString>("token");
        QTest::addColumn<QString>("variable");
        QTest::addColumn<bool>("dark");
        QTest::addColumn<bool>("highContrast");

        const QList<std::pair<QString, QString>> tokens{
            {u"ink"_s, u"--ink"_s},         {u"ink2"_s, u"--ink2"_s},     {u"ink3"_s, u"--ink3"_s},
            {u"frameBase"_s, u"--frame"_s}, {u"sheet"_s, u"--sheet"_s},   {u"solidFrame"_s, u"--frame-solid"_s},
            {u"raised"_s, u"--raise"_s},    {u"sunk"_s, u"--sunk"_s},     {u"line"_s, u"--line"_s},
            {u"line2"_s, u"--line2"_s},     {u"danger"_s, u"--danger"_s}, {u"fill"_s, u"--fill"_s},
            {u"fill2"_s, u"--fill2"_s},
        };
        for (const bool dark : {false, true}) {
            for (const bool highContrast : {false, true}) {
                for (const auto &[token, variable] : tokens) {
                    // The style sheet keeps the light fill in the dark theme with high contrast, which is almost
                    // invisible there (1.05:1). The theme keeps the dark one. See spec 0011, exception 1.
                    if (dark && highContrast && token.startsWith("fill"_L1)) {
                        continue;
                    }
                    QTest::addRow("%s%s%s", qPrintable(token), dark ? ", dark" : "", highContrast ? ", contrast" : "")
                        << token << variable << dark << highContrast;
                }
            }
        }
    }

    void colorMatchesTheStyleSheet()
    {
        QFETCH(QString, token);
        QFETCH(QString, variable);
        QFETCH(bool, dark);
        QFETCH(bool, highContrast);

        set(u"dark"_s, dark);
        set(u"highContrast"_s, highContrast);
        const QColor expected = PrototypeStyle::color(variables(dark, highContrast).value(variable));
        QVERIFY(expected.isValid());
        compareColors(themeColor(token), expected);
    }

    // The outline and the inner line of glass surfaces: inset 0 0 0 1px <color> and 0 0 0 1px <color>.
    void glassLinesMatchTheStyleSheet_data()
    {
        QTest::addColumn<bool>("dark");
        QTest::newRow("light") << false;
        QTest::newRow("dark") << true;
    }

    void glassLinesMatchTheStyleSheet()
    {
        QFETCH(bool, dark);
        set(u"dark"_s, dark);
        const auto values = variables(dark, false);
        const auto lastColor = [](const QString &shadow) {
            return PrototypeStyle::color(shadow.section("px "_L1, -1));
        };
        compareColors(themeColor(u"edge"_s), lastColor(values.value(u"--edge"_s)));
        compareColors(themeColor(u"rim"_s), lastColor(values.value(u"--rim"_s)));
    }

    void shadowMatchesTheStyleSheet_data()
    {
        QTest::addColumn<QString>("token");
        QTest::addColumn<QString>("variable");
        QTest::addColumn<bool>("dark");
        for (const bool dark : {false, true}) {
            for (const char level : {'1', '2', '3'}) {
                QTest::addRow("shadow%c%s", level, dark ? ", dark" : "")
                    << (u"shadow"_s + QLatin1Char(level)) << (u"--sh"_s + QLatin1Char(level)) << dark;
            }
        }
    }

    void shadowMatchesTheStyleSheet()
    {
        QFETCH(QString, token);
        QFETCH(QString, variable);
        QFETCH(bool, dark);
        set(u"dark"_s, dark);
        const auto expected = PrototypeStyle::shadows(variables(dark, false).value(variable));
        const QVariantList actual = value(token).value<QJSValue>().toVariant().toList();
        QCOMPARE(expected.size(), 2);
        QCOMPARE(actual.size(), expected.size());
        for (qsizetype i = 0; i < expected.size(); ++i) {
            const QVariantMap layer = actual[i].toMap();
            QCOMPARE(layer.value(u"y"_s).toDouble(), expected[i].y);
            QCOMPARE(layer.value(u"blur"_s).toDouble(), expected[i].blur);
            compareColors(layer.value(u"color"_s).value<QColor>(), expected[i].color);
        }
    }

    void accentMatchesTheScript_data()
    {
        QTest::addColumn<QString>("id");
        QTest::addColumn<bool>("dark");
        for (const bool dark : {false, true}) {
            for (auto accent = m_accents.keyBegin(); accent != m_accents.keyEnd(); ++accent) {
                QTest::addRow("%s%s", qPrintable(*accent), dark ? ", dark" : "") << *accent << dark;
            }
        }
    }

    void accentMatchesTheScript()
    {
        QFETCH(QString, id);
        QFETCH(bool, dark);
        set(u"accentId"_s, id);
        set(u"dark"_s, dark);
        const Accent expected = m_accents.value(id);
        const QColor color = dark ? expected.dark : expected.light;
        compareColors(themeColor(u"accent"_s), color);
        // O.apply() in design/orla-core.js: --on-accent is white in the light theme.
        const QColor ink = dark ? expected.ink : QColor(Qt::white);
        compareColors(themeColor(u"accentInk"_s), ink);
        QVERIFY2(contrast(color, ink) >= 4.5, "text on the accent color is hard to read");

        // --sel and --sel2: 15% and 26% of the accent.
        const auto translucent = [&](float alpha) {
            QColor result = color;
            result.setAlphaF(alpha);
            return result;
        };
        compareColors(themeColor(u"selection"_s), translucent(.15F));
        compareColors(themeColor(u"selection2"_s), translucent(.26F));
        QVERIFY(variables(false, false).value(u"--sel"_s).contains("15%"_L1));
        QVERIFY(variables(false, false).value(u"--sel2"_s).contains("26%"_L1));
    }

    void unknownAccentFallsBackToTheDefault()
    {
        set(u"accentId"_s, u"does-not-exist"_s);
        compareColors(themeColor(u"accent"_s), m_accents.value(u"mare"_s).light);
    }

    void customAccentMatchesTheScript_data()
    {
        QTest::addColumn<QColor>("source");
        for (const char *name : {"#0b7480", "#ffff00", "#ffffff", "#000000", "#ff0000", "#3b5cff", "#808080"}) {
            QTest::newRow(name) << QColor::fromString(QLatin1StringView(name));
        }
    }

    // Runs the prototype's own O.tune() and compares the result.
    void customAccentMatchesTheScript()
    {
        QFETCH(QColor, source);
        static const QRegularExpression helpers(u"const rgb = \\(h\\).*?\\n  O\\.tune = .*?\\n"_s,
                                                QRegularExpression::DotMatchesEverythingOption);
        const auto match = helpers.match(m_script);
        QVERIFY(match.hasMatch());
        const QJSValue tune =
            m_engine->evaluate(u"(function() { const O = {}, clamp = (v, a, b) => Math.min(b, Math.max(a, v));"_s +
                               match.captured() + u"return O.tune })()"_s);
        QVERIFY2(tune.isCallable(), qPrintable(tune.toString()));
        const QJSValue expected = tune.call({source.name()});

        set(u"accentId"_s, u"custom"_s);
        set(u"customAccent"_s, source);
        compareColors(themeColor(u"accent"_s), QColor(expected.property(u"l"_s).toString()));
        compareColors(themeColor(u"accentInk"_s), QColor(Qt::white));
        set(u"dark"_s, true);
        compareColors(themeColor(u"accent"_s), QColor(expected.property(u"d"_s).toString()));
        compareColors(themeColor(u"accentInk"_s), QColor(expected.property(u"on"_s).toString()));
    }

    void fontSizeMatchesTheStyleSheet_data()
    {
        QTest::addColumn<int>("scale");
        for (const int scale : {85, 100, 135}) {
            QTest::addRow("%d%%", scale) << scale;
        }
    }

    void fontSizeMatchesTheStyleSheet()
    {
        QFETCH(int, scale);
        set(u"textScale"_s, scale);
        static const QRegularExpression pixels(u"^calc\\(([\\d.]+)px\\*var\\(--fs\\)\\)$"_s);
        const auto values = variables(false, false);
        for (int level = 0; level < 6; ++level) {
            const auto match = pixels.match(values.value(u"--f%1"_s.arg(level)));
            QVERIFY(match.hasMatch());
            QCOMPARE(value(u"f%1"_s.arg(level)).toDouble(), match.captured(1).toDouble() * scale / 100);
        }
    }

    // Measures of the controls, each one from the rule named in the row.
    void measureMatchesTheStyleSheet_data()
    {
        QTest::addColumn<QString>("token");
        QTest::addColumn<QString>("selector");
        QTest::addColumn<QString>("property");
        QTest::addColumn<int>("part");

        // The part is the position in a shorthand, such as the second value of "padding: 0 15px".
        const auto row = [](const char *token, const char *selector, const char *property, int part = 0) {
            QTest::newRow(token) << QString::fromLatin1(token) << QString::fromLatin1(selector)
                                 << QString::fromLatin1(property) << part;
        };
        row("controlHeight", ".btn", "height");
        row("buttonRadius", ".btn", "border-radius");
        row("titleHeight", ".win .wh", "height");
        row("islandHeight", ".isl", "height");
        row("islandRadius", ".isl", "border-radius");
        row("dockRadius", ".dock", "border-radius");
        row("groupRadius", ".set", "border-radius");
        row("iconSize", ".os svg.i", "width");
        row("smallIconSize", ".os svg.s", "width");
        row("focusOffset", ".os :focus-visible", "outline-offset");
        row("buttonPadding", ".btn", "padding", 1);
        row("buttonGap", ".btn", "gap");
        row("disabledOpacity", ".btn:disabled", "opacity");
        row("iconButtonSize", ".ib", "width");
        row("iconButtonRadius", ".ib", "border-radius");
        row("iconButtonDisabledOpacity", ".ib:disabled", "opacity");
        row("fieldPadding", ".inp", "padding", 1);
        row("fieldFocusWidth", ".inp:focus", "box-shadow", 4);
        row("searchPadding", ".find .inp", "padding-left");
        row("overviewStripTopPadding", ".ovs", "padding", 0);
        row("overviewStripSidePadding", ".ovs", "padding", 1);
        row("overviewStripBottomPadding", ".ovs", "padding", 2);
        row("overviewStripGap", ".ovs", "gap");
        row("overviewDesktopRadius", ".ovt", "border-radius");
        row("overviewMarkRadius", ".ovm", "border-radius");
        row("overviewNameHeight", ".ovn", "height");
        row("overviewNameGap", ".ovn", "margin-top");
        row("overviewNamePadding", ".ovn", "padding", 1);
        row("overviewNameRadius", ".ovn", "border-radius");
        row("overviewNameSpacing", ".ovn", "gap");
        row("overviewNameMaximumWidth", ".ovn", "max-width");
        row("overviewPencilOpacity", ".ovn:hover svg", "opacity");
        row("overviewAddSpacing", ".ova", "gap");
        row("overviewAddLine", ".ova", "box-shadow", 4);
        row("overviewTitleSpacing", ".ovl", "gap");
        row("roundButtonSize", ".ovx", "width");
        row("searchIconOffset", ".find svg", "left");
        row("switchWidth", ".sw", "width");
        row("switchHeight", ".sw", "height");
        row("switchKnobSize", ".sw::after", "width");
        row("switchKnobPressedWidth", ".sw:active::after", "width");
        row("switchKnobMargin", ".sw::after", "left");
        row("sliderHeight", ".rng", "height");
        row("sliderTrackHeight", ".rng::-webkit-slider-runnable-track", "height");
        row("sliderKnobSize", ".rng::-webkit-slider-thumb", "width");
        row("panelRadius", ".panel", "border-radius");
        row("panelPadding", ".panel", "padding");
        row("layoutRadius", ".lay", "border-radius");
        row("layoutZoneRadius", ".lay button", "border-radius");
        row("offerPadding", ".asst", "padding");
        row("offerSpacing", ".asst", "gap");
        row("segmentHeight", ".seg button", "height");
        row("segmentPadding", ".seg button", "padding", 1);
        row("segmentRadius", ".seg button", "border-radius");
        row("segmentGap", ".seg button", "gap");
        row("segmentedPadding", ".seg", "padding");
        row("segmentedRadius", ".seg", "border-radius");
        row("segmentedSpacing", ".seg", "gap");
        row("sideItemHeight", ".nav", "height");
        row("sideItemPadding", ".nav", "padding", 1);
        row("sideItemRadius", ".nav", "border-radius");
        row("sideItemGap", ".nav", "gap");
        row("sheetMargin", ".sheet", "margin", 1);
        row("groupPadding", ".set", "padding", 1);
        row("groupVerticalPadding", ".set", "padding", 0);
        row("rowHeight", ".row", "min-height");
        row("rowPadding", ".row", "padding", 0);
        row("rowGap", ".row", "gap");
        row("barMargin", ".strip", "padding", 1);
        row("barOffset", ".strip", "padding", 0);
        row("fullBarPadding", ".strip[data-st=full]", "padding", 1);
        row("islandPadding", ".isl", "padding");
        row("islandSpacing", ".isl", "gap");
        row("islandButtonHeight", ".isl button", "height");
        row("islandButtonPadding", ".isl button", "padding", 1);
        row("islandButtonGap", ".isl button", "gap");
        row("pagerPadding", ".pgs", "padding", 1);
        row("pagerSpacing", ".pgs", "gap");
        row("pageWidth", ".pg", "min-width");
        row("currentPageWidth", ".pg[data-on=true]", "min-width");
        row("pageHeight", ".pg", "height");
        row("pageRadius", ".pg", "border-radius");
        row("dockSpacing", ".dock", "gap");
        row("dockPadding", ".dock", "padding", 0);
        row("dockLongPadding", ".dock", "padding", 1);
        row("edgeDockLongPadding", ".dock[data-st=edge]", "padding", 1);
        row("dockItemRadius", ".dk", "border-radius");
        row("dockStateGap", ".dst", "margin-left");
        row("dockSeparatorMargin", ".dsep", "margin", 1);
        row("dockStateSpacing", ".dst", "gap");
        row("dockStateMargin", ".dock[data-st=edge] .dst", "right");
        row("dockClockWidth", ".dock[data-side=left] .stq", "width");
        row("dockClockPadding", ".dock[data-side=left] .stq", "padding", 0);
        row("lockButtonSize", ".lkb", "width");
        row("lockControlHeight", ".lkp", "height");
        row("lockCardRadius", ".lkc", "border-radius");
        row("lockMenuWidth", ".lkm", "min-width");
        row("lockMenuRadius", ".lkm", "border-radius");
        row("lockMenuRow", ".lkm button", "height");
        row("lockMenuRowRadius", ".lkm button", "border-radius");
        row("pressedIconScale", ".dk:active img", "transform");
        row("tideOpacity", ".dk[data-open=true] .tide", "opacity");
        row("tideRadius", ".dk .tide", "border-radius");
        row("tideWidth", ".dk .tide", "width");
        row("activeTideWidth", ".dk[data-act=true] .tide", "width");
        row("tideThickness", ".dk .tide", "height");
        row("tipRadius", ".dk .tip", "border-radius");
        row("tipPadding", ".dk .tip", "padding", 1);
        row("tipVerticalPadding", ".dk .tip", "padding", 0);
        row("labelledItemWidth", ".dk.lbl", "flex", 2);
        row("labelledItemMinimumWidth", ".dk.lbl", "min-width");
        row("labelledItemStart", ".dk.lbl", "padding", 3);
        row("labelledItemEnd", ".dk.lbl", "padding", 1);
        row("labelledItemGap", ".dk.lbl", "gap");
        row("menuMinimumWidth", ".menu", "min-width");
        row("menuMaximumWidth", ".menu", "max-width");
        row("menuPadding", ".menu", "padding");
        row("menuRadius", ".menu", "border-radius");
        row("menuItemHeight", ".menu button", "height");
        row("menuItemPadding", ".menu button", "padding", 1);
        row("menuItemRadius", ".menu button", "border-radius");
        row("menuItemGap", ".menu button", "gap");
        row("menuLineMargin", ".menu .ln", "margin", 0);
        row("menuLineInset", ".menu .ln", "margin", 1);
        row("menuDisabledOpacity", ".menu button:disabled", "opacity");
        row("messageRadius", ".flash", "border-radius");
        row("messagePadding", ".flash", "padding", 1);
        row("messageVerticalPadding", ".flash", "padding", 0);
        row("launcherTopMargin", ".lp", "padding", 0);
        row("launcherMargin", ".lp", "padding", 1);
        row("launcherItemTopPadding", ".lapp", "padding", 0);
        row("launcherItemPadding", ".lapp", "padding", 1);
        row("launcherItemBottomPadding", ".lapp", "padding", 2);
        row("launcherIconGap", ".lapp", "gap");
        row("launcherPressedIconScale", ".lapp:active img", "transform");
        row("emptyPadding", ".empty", "padding");
        row("emptySpacing", ".empty", "gap");
        row("launcherRadius", ".lbox", "border-radius");
        row("launcherPadding", ".lbox", "padding");
        row("launcherSpacing", ".lbox", "gap");
        row("launcherItemRadius", ".lapp", "border-radius");
        row("launcherIconSize", ".lapp img", "width");
        row("widgetWidth", ".wgt", "width");
        row("widgetRadius", ".wgt", "border-radius");
        row("widgetPadding", ".wgt", "padding", 1);
        row("widgetVerticalPadding", ".wgt", "padding", 0);
        row("cardRadius", ".pick", "border-radius");
        row("cardPadding", ".pick", "padding", 0);
        row("cardBottomPadding", ".pick", "padding", 2);
        row("pictureRadius", ".mini", "border-radius");
        // Values inside a function: scale(.975) and translateX(18px).
        row("buttonPressedScale", ".btn:active", "transform");
        row("iconButtonPressedScale", ".ib:active", "transform");
        row("switchTravel", ".sw[data-on=true]::after", "transform");
        row("sliderPressedScale", ".rng:active::-webkit-slider-thumb", "transform");
    }

    void measureMatchesTheStyleSheet()
    {
        QFETCH(QString, token);
        QFETCH(QString, selector);
        QFETCH(QString, property);
        QFETCH(int, part);
        static const QRegularExpression number(u"^(?:\\w+\\()?([\\d.]+)(?:px)?\\)?$"_s);
        const QString declaration = m_style->declaration(selector, property);
        const auto match = number.match(declaration.section(u' ', part, part));
        QVERIFY2(match.hasMatch(), qPrintable(declaration));
        QCOMPARE(value(token).toDouble(), match.captured(1).toDouble());
    }

    // Measures and colors that the style sheet has inside of a longer value.
    void shellMatchesTheStyleSheet_data()
    {
        QTest::addColumn<QString>("token");
        QTest::addColumn<QString>("selector");
        QTest::addColumn<QString>("property");
        QTest::addColumn<QString>("written");
        const auto row = [](const char *token, const char *selector, const char *property, const char *written) {
            QTest::newRow(token) << QString::fromLatin1(token) << QString::fromLatin1(selector)
                                 << QString::fromLatin1(property) << QString::fromLatin1(written);
        };
        row("tideOffset", ".dk .tide", "bottom", "-%1px");
        row("overviewDropScale", ".ovd[data-over]", "transform", "scale(%1)");
        row("overviewDropLine", ".ovd[data-over] .ovt", "box-shadow", "0 0 0 %1px var(--accent)");
        row("overviewCurrentLine", ".ovd[data-on=true] .ovt", "box-shadow", "0 0 0 %1px #fff");
        row("overviewDesktopLift", ".ovt:hover", "transform", "translateY(-%1px)");
        row("overviewTitleGap", ".ovl", "top", "calc(100% + %1px)");
        row("roundButtonOffset", ".ovx", "top", "-%1px");
        row("tipGap", ".dk .tip", "bottom", "calc(100% + %1px)");
        row("tideDuration", ".dk .tide", "transition", "width %1s var(--ease)");
        row("hopDuration", ".dk[data-new=true] img", "animation", "hop %1s");
        row("launcherIconLift", ".lapp:hover img", "transform", "translateY(-%1px)");
        row("cardLift", ".pick:hover", "transform", "translateY(-%1px)");
        row("chosenCardLine", ".pick[data-on=true]", "box-shadow", "0 0 0 %1px var(--accent)");
        row("dockSeparatorLength", ".dsep", "height", "calc(var(--d)*%1)");
        row("labelledIconScale", ".dk.lbl img", "width", "calc(var(--d)*%1)");
        row("menuDensity", ".menu", "background", "calc(var(--glass) + %1)");
        row("launcherDensity", ".lbox", "background", "calc(var(--glass) + %1)");
        row("launcherWidth", ".lbox", "width", "min(%1px,");
        row("launcherHeight", ".lbox", "max-height", "min(%1px,");
        row("dockSizeDuration", ".dk", "transition", "width %1s ease-out");
        row("dockSlideDuration", ".dock", "transition", "transform %1s var(--ease)");
        row("popDuration", ".pick", "transition", "transform %1s var(--ease)");
        row("wallpaperDuration", ".wall", "transition", "opacity %1s ease");
    }
    void shellMatchesTheStyleSheet()
    {
        QFETCH(QString, token);
        QFETCH(QString, selector);
        QFETCH(QString, property);
        QFETCH(QString, written);
        const double number = value(token).toDouble() / (token.endsWith("Duration"_L1) ? 1000 : 1);
        QString text = QString::number(number);
        if (text.startsWith("0."_L1)) {
            text.remove(0, 1); // As the style sheet writes them.
        }
        const QString declaration = m_style->declaration(selector, property);
        QVERIFY2(declaration.contains(written.arg(text)), qPrintable(declaration + " has no "_L1 + written.arg(text)));
    }
    void shellColorsMatchTheStyleSheet()
    {
        compareColors(themeColor(u"veil"_s), PrototypeStyle::color(m_style->declaration(u".lp"_s, u"background"_s)));
        compareColors(themeColor(u"wallpaperBase"_s),
                      PrototypeStyle::color(m_style->declaration(u".wall"_s, u"background-color"_s)));
    }
    void wallpaperIsThatOfThePrototype()
    {
        QFile file(QStringLiteral(ORLA_DESIGN_DIR "/Main.dc.html"));
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QString page = QString::fromUtf8(file.readAll());
        const auto has = [this, &page](const QString &text, const QString &token) {
            return page.contains(text.arg(value(token).toString()));
        };
        QVERIFY(has(u"center: '%1px auto'"_s, u"wallpaperCenterWidth"_s));
        QVERIFY(has(u"tile: '%1px auto'"_s, u"wallpaperTileWidth"_s));
        QVERIFY(has(u"transform:scale(%1)"_s, u"wallpaperBlurScale"_s));
        QVERIFY(page.contains(u"background: %1; opacity: {{wallDim}}"_s.arg(themeColor(u"wallpaperShade"_s).name())));
    }

    void strongFocusWidensTheRing()
    {
        QCOMPARE(m_style->declaration(u".os :focus-visible"_s, u"outline"_s), u"2px solid var(--accent)"_s);
        QCOMPARE(value(u"focusWidth"_s).toInt(), 2);
        set(u"strongFocus"_s, true);
        QVERIFY(m_style->declaration(u":root[data-ring=on] :focus:not(.os):not(.app)"_s, u"outline"_s)
                    .startsWith("3px solid var(--accent)"_L1));
        QCOMPARE(value(u"focusWidth"_s).toInt(), 3);
    }

    void surfaceInksMatchTheStyleSheet()
    {
        compareColors(themeColor(u"dangerInk"_s),
                      PrototypeStyle::color(m_style->declaration(u".btn.p.d"_s, u"color"_s)));
        compareColors(themeColor(u"knob"_s), themeColor(u"raised"_s));
        set(u"dark"_s, true);
        compareColors(themeColor(u"dangerInk"_s),
                      PrototypeStyle::color(m_style->declaration(u"[data-theme=dark] .btn.p.d"_s, u"color"_s)));
        compareColors(themeColor(u"knob"_s),
                      PrototypeStyle::color(m_style->declaration(u"[data-theme=dark] .sw::after"_s, u"background"_s)));
    }

    // Each channel on its own, up to the maximum: the red of the dark danger is already there.
    void hoveredButtonIsBrighterAsInCss()
    {
        QCOMPARE(m_style->declaration(u".btn.p:hover"_s, u"filter"_s),
                 u"brightness(%1)"_s.arg(value(u"hoverBrightness"_s).toDouble()));
        set(u"dark"_s, true);
        compareColors(themeColor(u"litDanger"_s), QColor(255, 166, 150));
        compareColors(themeColor(u"litAccent"_s), QColor(99, 214, 224));
    }

    void fontsComeWithTheModule_data()
    {
        QTest::addColumn<QString>("loader");
        QTest::addColumn<QString>("family");
        QTest::addColumn<QString>("expected");
        QTest::newRow("text") << u"sansFont"_s << u"fontFamily"_s << u"Onest"_s;
        QTest::newRow("fixed width") << u"monoFont"_s << u"monoFontFamily"_s << u"JetBrains Mono"_s;
    }

    void fontsComeWithTheModule()
    {
        QFETCH(QString, loader);
        QFETCH(QString, family);
        QFETCH(QString, expected);
        const auto *font = value(loader).value<QObject *>();
        QVERIFY(font);
        QCOMPARE(font->property("status").toInt(), 1); // FontLoader.Ready
        QVERIFY(font->property("source").toUrl().toString().contains("/fonts/"_L1));
        QCOMPARE(value(family).toString(), expected);
    }

    void sheetRadiusFollowsTheWindow()
    {
        QCOMPARE(value(u"windowRadius"_s).toInt(), 16);
        QCOMPARE(value(u"sheetRadius"_s).toInt(), 11);
        set(u"windowRadius"_s, 4);
        QCOMPARE(value(u"sheetRadius"_s).toInt(), 0);
    }

    void motionMatchesTheStyleSheet()
    {
        const auto values = variables(false, false);
        QCOMPARE(values.value(u"--quick"_s), u".16s"_s);
        QCOMPARE(value(u"quickDuration"_s).toInt(), 160);
        QCOMPARE(values.value(u"--ease"_s), u"cubic-bezier(.22,.8,.24,1)"_s);
        const QVariantList curve = value(u"easingCurve"_s).value<QJSValue>().toVariant().toList();
        QCOMPARE(curve, (QVariantList{.22, .8, .24, 1., 1., 1.}));
    }

    void motionStopsWhenAsked_data()
    {
        QTest::addColumn<QString>("setting");
        QTest::addColumn<bool>("state");
        QTest::newRow("turned off") << u"motionRequested"_s << false;
        QTest::newRow("reduced motion") << u"reducedMotion"_s << true;
        QTest::newRow("power saving") << u"powerSaving"_s << true;
    }

    void motionStopsWhenAsked()
    {
        QFETCH(QString, setting);
        QFETCH(bool, state);
        set(setting, state);
        for (const char *duration :
             {"pressDuration", "quickDuration", "switchDuration", "mediumDuration", "wideDuration", "dockSizeDuration",
              "dockSlideDuration", "popDuration", "wallpaperDuration", "tideDuration", "hopDuration"}) {
            QCOMPARE(m_theme->property(duration).toInt(), 0);
        }
    }

private:
    [[nodiscard]] QHash<QString, QString> variables(bool dark, bool highContrast) const
    {
        QStringList selectors{u":root"_s};
        if (dark) {
            selectors.append(u":root[data-theme=dark]"_s);
        }
        if (highContrast) {
            selectors.append(u":root[data-contrast=on]"_s);
            if (dark) {
                selectors.append(u":root[data-contrast=on][data-theme=dark]"_s);
            }
        }
        return m_style->variables(selectors);
    }

    void set(const QString &name, const QVariant &newValue)
    {
        QVERIFY2(m_theme->setProperty(qPrintable(name), newValue), qPrintable(name));
    }

    [[nodiscard]] QVariant value(const QString &name) const
    {
        const QVariant result = m_theme->property(qPrintable(name));
        if (!result.isValid()) {
            qWarning() << "Theme has no" << name;
        }
        return result;
    }

    [[nodiscard]] QColor themeColor(const QString &name) const
    {
        return value(name).value<QColor>();
    }

    static void compareColors(const QColor &actual, const QColor &expected)
    {
        QVERIFY2(actual.isValid() && expected.isValid(), "invalid color");
        QCOMPARE(actual.name(QColor::HexArgb), expected.name(QColor::HexArgb));
    }

    std::unique_ptr<PrototypeStyle> m_style;
    QString m_script;
    QHash<QString, Accent> m_accents;
    std::unique_ptr<QQmlEngine> m_engine;
    QObject *m_theme = nullptr;
};

QTEST_MAIN(ThemeTest)

#include "tst_theme.moc"
