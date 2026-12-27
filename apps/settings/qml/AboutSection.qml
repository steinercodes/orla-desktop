import QtQuick
import Orla.Services
import Orla.Settings

Section {
    name: "about"
    title: qsTr("About")
    note: qsTr("Information of the system")
    symbol: "target"
    head: AboutHead {}
    groups: [
        {
            title: "",
            rows: [
                fact(qsTr("Version"), "", System.version),
                fact(qsTr("Name"), "", ComputerName.name),
                fact(qsTr("Style"), "", StyleNames.current),
                fact(qsTr("Screen"), "", System.screens),
                fact(qsTr("System"), "", System.product),
                fact(qsTr("Processor cores"), "", System.processors),
                ...(Battery.present ? [fact(qsTr("Battery"), "", qsTr("%1%").arg(Battery.percent))] : []),
                fact(qsTr("Applications"), "", String(Programs.list.length)),
                ...(Desks.available ? [fact(qsTr("Desktops"), "", String(Desks.list.length))] : [])
            ]
        },
        {
            title: "",
            rows: [
                button(qsTr("Introduction to Orla"), qsTr("The first steps of Orla, to choose again"), qsTr("See again"), () => ShellRequests.showWelcome())
            ]
        },
        {
            title: qsTr("Credits"),
            rows: [
                fact(qsTr("Created by"), "", System.creator),
                button(qsTr("Project on GitHub"), System.homepage.replace("https://", ""), qsTr("Open"), from => Programs.openAddress(System.homepage, from))
            ]
        }
    ]
}
