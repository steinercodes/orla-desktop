import QtQuick
import QtTest
// Brings the translation.
import Orla
import "../../src/lock/package/contents/lockscreen"

TestCase {
    id: testCase

    property FakeAuthenticator system
    property LockSession session

    name: "LockSession"

    Component { id: systemType; FakeAuthenticator {} }
    Component { id: sessionType; LockSession {} }
    SignalSpy { id: unlocked; signalName: "unlocked" }

    function init() {
        system = createTemporaryObject(systemType, testCase)
        session = createTemporaryObject(sessionType, testCase, {
            authenticator: system, minimumFailureGap: 0, answerLifetime: 30000
        })
        unlocked.target = session
        unlocked.clear()
    }

    function openWithQuestion() {
        session.open()
        system.ask("Password: ", true)
    }
    // Sent a moment later, never in the same instant.
    function answer(text) {
        const before = system.answers.length
        session.draft = text
        session.submit()
        tryVerify(() => system.answers.length === before + 1, 1000)
    }

    function test_nothing_is_asked_before_the_screen_opens() {
        compare(system.starts, 0)
        verify(!session.opened)
        session.open()
        verify(session.opened)
        compare(system.starts, 1)
        verify(!session.asking)
        system.ask("Password: ", true)
        verify(session.asking)
        compare(session.status, "Digite sua senha")
    }

    // At a login nobody enters because the computer was turned on. At a lock, whoever opened the question already said it.
    function test_account_without_a_password_data() {
        return [{ tag: "lock", confirms: false }, { tag: "login", confirms: true }]
    }
    function test_account_without_a_password(data) {
        session.confirmsEntrance = data.confirms
        session.open()
        system.succeeded()
        compare(unlocked.count, data.confirms ? 0 : 1)
        compare(session.waiting, data.confirms)
        if (!data.confirms) {
            return
        }
        compare(session.status, "Que bom ver você")
        // It does not ask again meanwhile.
        const starts = system.starts
        wait(700)
        compare(system.starts, starts)
        session.close()
        verify(!session.waiting)
        compare(system.stops, 1)
        compare(unlocked.count, 0)
        session.open()
        system.succeeded()
        session.submit()
        compare(unlocked.count, 1)
        // The session did not begin, and the person can try again.
        system.complain("Sem sessão")
        system.failed(0, null)
        verify(!session.waiting)
        compare(session.status, "Sem sessão")
        tryVerify(() => system.starts > starts + 1, 2000)
        system.succeeded()
        verify(session.waiting && session.canAnswer)
    }
    function test_right_answer_at_a_login() {
        session.confirmsEntrance = true
        openWithQuestion()
        answer("orla")
        system.succeeded()
        compare(unlocked.count, 1)
    }

    // The locker ignores a start while its worker is still loading, and says so to nobody.
    function test_start_is_repeated_until_the_question_arrives() {
        session.open()
        tryVerify(() => system.starts >= 3, 2000)
        system.ask("Password: ", true)
        const starts = system.starts
        wait(700)
        compare(system.starts, starts)
    }

    function test_answer_goes_only_to_the_system_and_leaves_the_field() {
        openWithQuestion()
        answer("maresia42")
        compare(system.answers, ["maresia42"])
        compare(session.draft, "")
        verify(session.checking)
        compare(unlocked.count, 0)
        system.succeeded()
        compare(unlocked.count, 1)
    }

    function test_answer_typed_before_the_question_is_sent_once() {
        session.open()
        session.draft = "maresia42"
        session.submit()
        compare(system.answers, [])
        verify(session.checking)
        system.ask("Password: ", true)
        tryCompare(system, "answers", ["maresia42"], 1000)
        wait(100)
        compare(system.answers, ["maresia42"])
    }

    function test_empty_password_is_not_sent() {
        openWithQuestion()
        session.submit()
        wait(100)
        compare(system.answers, [])
        verify(!session.checking)
    }

    function test_only_the_system_unlocks() {
        openWithQuestion()
        answer("a")
        system.failed(0, null)
        session.close()
        session.open()
        compare(unlocked.count, 0)
    }

    function test_wrong_answer_asks_again() {
        openWithQuestion()
        answer("errada")
        const starts = system.starts
        system.failed(0, null)
        compare(session.status, "Senha incorreta. Tente de novo")
        verify(session.rejected)
        verify(!session.checking)
        compare(system.starts, starts + 1)
        system.ask("Password: ", true)
        compare(session.status, "Senha incorreta. Tente de novo")
        session.draft = "m"
        compare(session.status, "Digite sua senha")
        tryVerify(() => !session.rejected, 1000)
    }

    // The refusal is known when the delay starts. The answer itself only comes when it ends.
    function test_delay_shows_the_refusal_at_once_and_blocks_answers() {
        openWithQuestion()
        answer("errada")
        system.loginFailedDelayStarted(0, null, 2000000)
        compare(session.status, "Senha incorreta. Tente de novo")
        verify(session.delayed)
        session.draft = "outra"
        session.submit()
        wait(100)
        compare(system.answers, ["errada"])
        system.failed(0, null)
        verify(!session.delayed)
        compare(session.status, "Senha incorreta. Tente de novo")
    }

    function test_long_delay_counts_the_seconds() {
        openWithQuestion()
        answer("errada")
        system.loginFailedDelayStarted(0, null, 5000000)
        compare(session.status, "Senha incorreta. Espere 5 s")
        tryCompare(session, "status", "Senha incorreta. Espere 4 s", 2000)
    }

    // Leaving would end the process that is enforcing the delay.
    function test_delay_and_check_cannot_be_left() {
        openWithQuestion()
        answer("errada")
        session.close()
        verify(session.opened)
        system.loginFailedDelayStarted(0, null, 2000000)
        session.close()
        verify(session.opened)
        compare(system.stops, 0)
        system.failed(0, null)
        session.close()
        verify(!session.opened)
        compare(system.stops, 1)
    }

    // At a login, the account may change while the answer for the other one is checked.
    function test_another_account_does_not_wait() {
        openWithQuestion()
        answer("da outra pessoa")
        verify(session.checking)
        session.close()
        verify(session.opened)
        const starts = system.starts
        session.abandon()
        verify(!session.opened && !session.checking)
        compare(system.stops, 1)
        session.open()
        compare(system.starts, starts + 1)
        system.ask("Password: ", true)
        answer("nova")
        compare(system.answers[system.answers.length - 1], "nova")
        // One that was about to be sent never goes to the next account.
        session.draft = "quase"
        session.abandon()
        session.minimumFailureGap = 0
        const sent = system.answers.length
        wait(100)
        compare(system.answers.length, sent)
    }

    function test_system_message_wins_over_ours() {
        openWithQuestion()
        answer("errada")
        system.tell("A conta está bloqueada. (10 minutos restantes)")
        system.failed(0, null)
        compare(session.status, "A conta está bloqueada. (10 minutos restantes)")
    }

    function test_second_question_is_shown_with_its_own_text() {
        openWithQuestion()
        answer("maresia42")
        system.ask("Código de verificação: ", false)
        verify(session.asking)
        verify(!session.secret)
        compare(session.status, "Código de verificação")
        answer("736251")
        compare(system.answers, ["maresia42", "736251"])
        system.failed(0, null)
        compare(session.status, "Resposta incorreta. Tente de novo")
    }

    function test_question_that_is_not_a_password_accepts_an_empty_answer() {
        openWithQuestion()
        answer("maresia42")
        system.ask("Toque na chave e pressione Enter", false)
        session.submit()
        tryCompare(system, "answers", ["maresia42", ""], 1000)
    }

    function test_a_failed_fingerprint_is_not_a_wrong_password() {
        openWithQuestion()
        session.draft = "mar"
        system.failed(1, null)
        compare(session.draft, "mar")
        compare(session.status, "Digite sua senha")
        verify(!session.rejected)
    }

    // After four failures in less than two seconds each, the locker gives up until it is restarted.
    function test_answers_keep_a_distance_from_the_last_failure() {
        session.minimumFailureGap = 400
        openWithQuestion()
        answer("um")
        system.failed(0, null)
        system.ask("Password: ", true)
        session.draft = "dois"
        session.submit()
        wait(100)
        compare(system.answers, ["um"])
        verify(session.checking)
        tryCompare(system, "answers", ["um", "dois"], 1000)
        compare(session.draft, "")
    }

    function test_failure_without_a_question_does_not_loop() {
        session.minimumFailureGap = 400
        session.open()
        system.complain("Serviço indisponível")
        const starts = system.starts
        system.failed(0, null)
        compare(system.starts, starts)
        compare(session.status, "Serviço indisponível")
        tryVerify(() => system.starts > starts, 1500)
    }

    function test_silent_system_is_reported() {
        session.silenceLimit = 100
        session.open()
        tryCompare(session, "status", "A autenticação do sistema não respondeu. Tentando de novo", 1000)
        system.ask("Password: ", true)
        compare(session.status, "Digite sua senha")
    }

    function test_forgotten_answer_is_cleared() {
        session.answerLifetime = 150
        openWithQuestion()
        session.draft = "mares"
        tryCompare(session, "draft", "", 1000)
        session.draft = "mares"
        session.close()
        compare(session.draft, "")
    }

    function test_help_explains_without_opening() {
        openWithQuestion()
        session.explainRecovery()
        compare(session.status, "Quem administra este computador pode definir uma senha nova")
        compare(system.answers, [])
        compare(unlocked.count, 0)
    }

    // The process that talks to PAM ended. Only a request to stop makes the locker start another one.
    function test_lost_authentication_process_is_replaced() {
        session.minimumFailureGap = 100
        session.open()
        system.failed(0, null)
        compare(system.stops, 1)
        const starts = system.starts
        tryVerify(() => system.starts > starts, 1000)
        system.ask("Password: ", true)
        session.draft = "maresia42"
        session.submit()
        tryCompare(system, "answers", ["maresia42"], 1000)
        // After an answer, stopping would end the process that enforces the delay.
        system.failed(0, null)
        compare(system.stops, 1)
    }
}
