#include <QTest>

#include <security/pam_appl.h>

namespace {

int noAnswers(int, const pam_message **, pam_response **, void *)
{
    return PAM_CONV_ERR;
}

} // namespace

// The script of this service accepts everybody. Outside the laboratory the module must refuse anyway.
class PamRefusalTest : public QObject
{
    Q_OBJECT

private slots:
    void refusesOutsideTheLaboratory()
    {
        const pam_conv conversation{.conv = noAnswers, .appdata_ptr = nullptr};
        pam_handle_t *handle = nullptr;
        QCOMPARE(pam_start_confdir("orla-lab-test", "visitante", &conversation, SERVICE_DIR, &handle), PAM_SUCCESS);
        const int result = pam_authenticate(handle, 0);
        pam_end(handle, result);
        QCOMPARE(result, PAM_PERM_DENIED);
    }
};

QTEST_GUILESS_MAIN(PamRefusalTest)

#include "tst_pam_refusal.moc"
