import Orla
import Orla.Services

Section {
    id: root

    // A window for development does not change the accounts of the computer where it runs.
    readonly property string away: Accounts.available ? "" : qsTr("The accounts service of the system is not answering")
    readonly property string fixed: PasswordChange.available ? "" : qsTr("This session does not change the password")
    readonly property string alone: LoginScreen.available ? ""
        : !ScreenLock.available ? qsTr("This session has no lock screen")
        : qsTr("Whoever opened this session does not show the login screen during it. Leave to change accounts")

    // "then" gets a password that was written twice.
    function askNew(title, text, then) {
        Guide.ask({
            title: title, text: text, label: qsTr("New password"), confirmation: qsTr("Continue"), secret: true, length: 500,
            run: first => Guide.ask({
                title: qsTr("Repeat to confirm"), label: qsTr("New password"), confirmation: qsTr("Finish"), secret: true, length: 500,
                check: second => second === first ? "" : qsTr("It is not the same as the one before"),
                run: () => then(first)
            })
        })
    }
    function changePassword() {
        const change = present => askNew(qsTr("New password"), "", next => PasswordChange.change(present, next))
        if (Accounts.own.entrance === Accounts.WithoutPassword) {
            change("")
            return
        }
        Guide.ask({
            title: qsTr("Current password"), text: qsTr("The system checks it. Orla does not keep it."), label: qsTr("Password"),
            confirmation: qsTr("Continue"), secret: true, length: 500, run: change
        })
    }
    function add() {
        Guide.ask({
            title: qsTr("New account"), text: qsTr("It begins with its own files and settings."), label: qsTr("Name of the person"),
            confirmation: qsTr("Continue"), length: 60,
            check: name => Accounts.others.concat([Accounts.own]).some(one => one.name.toLowerCase() === name.toLowerCase())
                ? qsTr("There is already an account with this name") : "",
            run: name => {
                const login = Accounts.loginFor(name)
                askNew(qsTr("Password for %1").arg(name), qsTr("The name to enter will be “%1”.").arg(login),
                    password => Accounts.add(name, login, password))
            }
        })
    }
    function remove(account) {
        Guide.ask({
            title: qsTr("Remove %1?").arg(account.name), text: qsTr("This person will not be able to enter any more."),
            option: qsTr("Also delete the files of the account"), confirmation: qsTr("Remove"), danger: true,
            run: withFiles => Accounts.remove(account.id, withFiles)
        })
    }
    function other(account) {
        const isClosed = account.entrance === Accounts.Closed
        const controls = []
        if (isClosed) {
            controls.push({ kind: "button", value: qsTr("Create password"),
                run: () => askNew(qsTr("Password for %1").arg(account.name), "", password => Accounts.setPassword(account.id, password)) })
        } else if (LoginScreen.available) {
            controls.push({ kind: "button", value: qsTr("Enter"), run: () => LoginScreen.open() })
        }
        controls.push({ kind: "action", value: qsTr("Remove %1").arg(account.name), symbol: "trash", run: () => remove(account) })
        return Object.assign(row(account.name, AccountNames.entrance(account.entrance), ...controls),
            { face: { name: account.name, picture: account.picture } })
    }

    name: "user"
    title: qsTr("Accounts")
    note: qsTr("Each account has its own files, windows and settings")
    symbol: "users"
    head: AccountHead {}
    groups: [
        {
            title: "",
            rows: [
                Object.assign(row(qsTr("Your name"), qsTr("Appears in the menu and on the lock screen"),
                    { kind: "text", value: OwnAccount.name, length: 60, set: name => Accounts.setOwnName(name) }), { reason: away }),
                list(qsTr("Color of the account"), "", Object.keys(Theme.accents).map(id => [id, Theme.accents[id].name]),
                    AccountPreferences.color, color => AccountPreferences.color = color),
                Object.assign(row(qsTr("Name of this computer"), qsTr("Appears at the beginning of the settings"),
                    { kind: "text", value: ComputerName.name, length: 60, set: name => ComputerName.change(name) }),
                    { reason: ComputerName.available ? "" : qsTr("This session does not change the name of the computer") })
            ]
        },
        {
            title: qsTr("To enter"),
            rows: [
                Object.assign(row(qsTr("Password"), qsTr("The one of the system. It also opens the locked screen"),
                    { kind: "button", value: Accounts.own.entrance === Accounts.WithoutPassword ? qsTr("Create password") : qsTr("Change"),
                      disabled: PasswordChange.busy, run: () => changePassword() }), { symbol: "key", reason: fixed })
            ]
        },
        {
            title: qsTr("Other accounts"),
            isLong: true,
            rows: [
                ...Accounts.others.map(account => other(account)),
                Object.assign(row(qsTr("New account"), qsTr("Begins with its own files and settings"),
                    { kind: "button", value: qsTr("Add"), primary: true, disabled: Accounts.busy, run: () => add() }), { symbol: "plus", reason: away })
            ]
        },
        {
            title: qsTr("Session"),
            rows: [
                Object.assign(button(qsTr("Switch accounts"), qsTr("Your windows come back when you enter again"), qsTr("Switch"),
                    () => LoginScreen.open()), { reason: alone }),
                Object.assign(button(qsTr("Leave the account"), qsTr("Closes all the windows"), qsTr("Leave"), () => Desks.leaveSession()),
                    { reason: Desks.available ? "" : qsTr("The shell of Orla is not answering") })
            ]
        }
    ]
}
