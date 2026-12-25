import QtQuick
import Freesbee.UI
import Freesbee.Settings

// FreeBSD: the system Freesbee runs on, where to learn more, and a way to
// give back. Freesbee takes no donations of its own; it points to the FreeBSD
// Foundation, which funds work on FreeBSD (desktop work included).
// No FreeBSD logo here: the Foundation's trademark policy asks for
// permission to use it.
SettingsPage {
    id: page

    title: qsTr("FreeBSD")

    component Paragraph: Text {
        width: parent ? parent.width : 0
        wrapMode: Text.Wrap
        color: Theme.textPrimary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textSm
        lineHeight: 1.2
    }

    component LinkRow: SettingRow {
        id: row
        property string url: ""

        Button {
            text: qsTr("Open")
            iconName: Icons.arrowSquareOut
            variant: Button.Variant.Outlined
            size: Button.Size.Sm
            anchors.verticalCenter: parent.verticalCenter
            Accessible.name: qsTr("Open %1").arg(row.label)
            onClicked: Qt.openUrlExternally(row.url)
        }
    }

    Paragraph {
        text: qsTr("Freesbee runs on FreeBSD, a free operating system made by a community of volunteers since 1993 and descended from the BSD Unix of the University of California, Berkeley. It is known for its stability, its documentation, ZFS and a base system developed as one piece.")
    }

    SettingsGroup {
        SettingRow {
            label: qsTr("This computer")
            value: SettingsSystem.osName
        }
    }

    SettingsGroup {
        heading: qsTr("Learn")

        LinkRow {
            label: qsTr("FreeBSD Handbook")
            description: qsTr("The complete guide: installing, packages, networking, ZFS and more")
            url: "https://docs.freebsd.org/en/books/handbook/"
        }
        LinkRow {
            label: qsTr("FreeBSD Forums")
            description: qsTr("Questions and help from other users")
            url: "https://forums.freebsd.org/"
        }
        LinkRow {
            label: qsTr("freebsd.org")
            description: qsTr("News, releases and security advisories")
            url: "https://www.freebsd.org/"
        }
    }

    SettingsGroup {
        heading: qsTr("Support FreeBSD")
        note: qsTr("Freesbee does not ask for donations of its own. If you would like to give back, the FreeBSD Foundation is the best place: it funds development, including work that makes FreeBSD better on laptops and desktops.")

        SettingRow {
            label: qsTr("The FreeBSD Foundation")
            description: qsTr("A non-profit that supports the FreeBSD Project: it pays for development, infrastructure, security work and events.")

            Button {
                text: qsTr("Donate")
                iconName: Icons.heart
                size: Button.Size.Sm
                anchors.verticalCenter: parent.verticalCenter
                Accessible.name: qsTr("Donate to the FreeBSD Foundation")
                onClicked: Qt.openUrlExternally("https://freebsdfoundation.org/donate/")
            }
        }
    }

    Text {
        width: parent.width
        wrapMode: Text.Wrap
        text: qsTr("FreeBSD is a registered trademark of The FreeBSD Foundation. Freesbee is an independent project: it is not an official project of the FreeBSD Project or the FreeBSD Foundation, nor endorsed by them.")
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textXs
    }
}
