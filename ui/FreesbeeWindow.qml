import QtQuick
import QtQuick.Window
import Mahina

// Base window for freesbee apps: applies the freesbee theme and paints the
// themed background. Set `visible: true` as with any Window.
//
// `menus` (Mahina MenuBar's format) go to the top bar of freesbee-shell while
// this window has focus.
//
// `helpPage` names the app's page in Help (usually its id: "calculator"):
// F1 opens it, and the Help menu gets "<appName> Help" first (a Help menu is
// added when the app has none).
Window {
    id: window

    property var menus: []
    property string helpPage: ""
    property string appName: Qt.application.displayName

    readonly property var publishedMenus: {
        if (helpPage === "")
            return menus
        const item = { label: qsTr("%1 Help").arg(appName), shortcut: "F1", action: () => AppHelp.open(window.helpPage) }
        const last = menus.length > 0 ? menus[menus.length - 1] : null
        if (last && last.label === qsTr("Help")) {
            const items = last.items.length > 0 ? [item, { separator: true }].concat(last.items) : [item]
            return menus.slice(0, -1).concat([{ label: last.label, items: items }])
        }
        return menus.concat([{ label: qsTr("Help"), items: [item] }])
    }

    color: Theme.background
    minimumWidth: 320
    minimumHeight: 200

    Component.onCompleted: FreesbeeTheme.apply()

    onPublishedMenusChanged: if (active) MenuExport.publish(publishedMenus)
    onActiveChanged: if (active) MenuExport.publish(publishedMenus)

    Shortcut {
        sequence: "F1"
        enabled: window.helpPage !== ""
        onActivated: AppHelp.open(window.helpPage)
    }
}
