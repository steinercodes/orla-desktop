#include "lab_script.h"

#include <QTest>

using namespace orla::lab;

class LabScriptTest : public QObject
{
    Q_OBJECT

private slots:
    void readsEveryStep()
    {
        const auto steps = parseScript("# comment\n"
                                       "ask-secret\tSenha: \tcerta\n"
                                       "\n"
                                       "ask-visible\tCódigo: \t123\n"
                                       "info\tAguarde\n"
                                       "sleep-ms\t20\n"
                                       "return\ttoo-many\n");
        QVERIFY(steps.has_value());
        const std::vector<Step> expected{{StepKind::AskSecret, "Senha: ", "certa"},
                                         {StepKind::AskVisible, "Código: ", "123"},
                                         {StepKind::Info, "Aguarde", ""},
                                         {StepKind::SleepMilliseconds, "20", ""},
                                         {StepKind::Return, "too-many", ""}};
        QVERIFY(*steps == expected);
    }

    void rejectsInvalidSteps_data()
    {
        QTest::addColumn<QByteArray>("text");
        QTest::newRow("unknown step") << QByteArray("allow\teveryone");
        QTest::newRow("question without an answer") << QByteArray("ask-secret\tSenha: ");
        QTest::newRow("not a number") << QByteArray("sleep-ms\tlong");
        QTest::newRow("too many fields") << QByteArray("info\tone\ttwo");
    }

    void rejectsInvalidSteps()
    {
        QFETCH(QByteArray, text);
        const auto steps = parseScript(std::string_view("info\tok\n" + text));
        QVERIFY(!steps.has_value());
        QCOMPARE(QByteArray::fromStdString(steps.error()), QByteArray("invalid step in line 2"));
    }
};

QTEST_GUILESS_MAIN(LabScriptTest)

#include "tst_lab_script.moc"
