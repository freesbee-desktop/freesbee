pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic as QQC
import Freesbee.UI
import Freesbee.Help

// Help: the topics in a sidebar (with search) and the page on the right,
// with back and forward as in a browser. Pages are Markdown files installed
// with Freesbee (HelpLibrary); links between them open here, links to the
// web open in the browser.
Item {
    id: root

    signal closeRequested()

    property string page: ""
    property var backStack: []
    property var forwardStack: []
    readonly property string title: page !== "" ? Help.title(page) : qsTr("Help")
    // Shown when a web link could not be opened (no browser installed).
    property string unopened: ""

    readonly property var results: search.text.trim() !== "" ? Help.search(search.text) : []

    function go(target) {
        if (target === page)
            return
        if (page !== "")
            backStack = backStack.concat([page])
        forwardStack = []
        show(target)
    }
    function back() {
        if (backStack.length === 0)
            return
        forwardStack = forwardStack.concat([page])
        show(backStack[backStack.length - 1])
        backStack = backStack.slice(0, -1)
    }
    function forward() {
        if (forwardStack.length === 0)
            return
        backStack = backStack.concat([page])
        show(forwardStack[forwardStack.length - 1])
        forwardStack = forwardStack.slice(0, -1)
    }
    function show(target) {
        page = target
        unopened = ""
        render()
        flick.contentY = 0
    }
    function render() {
        // Freesbee's primary is navy, too close to the text for links.
        Help.show(text.textDocument, page, Theme.info, Theme.hover, Theme.border)
    }
    function focusSearch() {
        search.forceActiveFocus()
        search.selectAll()
    }
    function followLink(link) {
        const target = Help.resolveLink(page, link)
        if (target.kind === "page")
            go(target.page)
        else if (target.kind === "external" && !Help.openExternal(target.url))
            unopened = target.url
    }

    Component.onCompleted: show(Help.startPage)
    // Opened again (F1 in another app): that page, in this window.
    Connections {
        target: AppInstance
        function onOpened(request) {
            // With no page (from Apps), the window only comes forward.
            if ((request[0] ?? "") !== "")
                root.go(Help.pageFor(request[0]))
        }
    }
    // Colors follow the theme (dark mode).
    Connections {
        target: Theme
        function onDarkChanged() { root.render() }
    }

    readonly property var menus: [
        { label: qsTr("File"), items: [
            { label: qsTr("Close Window"), shortcut: "Ctrl+W", action: () => root.closeRequested() }
        ]},
        { label: qsTr("Edit"), items: [
            { label: qsTr("Copy"),       shortcut: "Ctrl+C", action: () => text.copy() },
            { label: qsTr("Select All"), shortcut: "Ctrl+A", action: () => text.selectAll() },
            { separator: true },
            { label: qsTr("Search"),     shortcut: "Ctrl+F", action: () => root.focusSearch() }
        ]},
        { label: qsTr("Go"), items: [
            { label: qsTr("Back"),    shortcut: "Alt+Left",  action: () => root.back() },
            { label: qsTr("Forward"), shortcut: "Alt+Right", action: () => root.forward() },
            { separator: true },
            { label: qsTr("Home"),    shortcut: "Alt+Home",  action: () => root.go("index.md") }
        ]}
    ]

    Shortcut { sequence: "Ctrl+W"; onActivated: root.closeRequested() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut { sequence: "Ctrl+F"; onActivated: root.focusSearch() }
    Shortcut { sequences: ["Alt+Left", "Ctrl+["]; onActivated: root.back() }
    Shortcut { sequences: ["Alt+Right", "Ctrl+]"]; onActivated: root.forward() }
    Shortcut { sequence: "Alt+Home"; onActivated: root.go("index.md") }

    // --------------------------------------------------------------- Sidebar
    component SidebarItem: Rectangle {
        id: item

        property string label: ""
        property string detail: ""
        property bool selected: false
        signal clicked()

        width: parent ? parent.width : 0
        height: detail !== "" ? labelText.height + detailText.height + Theme.sp2 * 2 : 30
        radius: Theme.radiusSm
        color: selected ? Qt.rgba(Qt.color(Theme.primary).r, Qt.color(Theme.primary).g, Qt.color(Theme.primary).b, 0.14)
             : hover.hovered ? Theme.hover : "transparent"

        Accessible.role: Accessible.Button
        Accessible.name: label

        Text {
            id: labelText
            anchors { left: parent.left; right: parent.right; leftMargin: Theme.sp2; rightMargin: Theme.sp2 }
            y: item.detail !== "" ? Theme.sp2 : (item.height - height) / 2
            text: item.label
            elide: Text.ElideRight
            color: Theme.textPrimary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            font.weight: item.selected ? Font.Medium : Font.Normal
        }
        Text {
            id: detailText
            visible: item.detail !== ""
            anchors { left: labelText.left; right: labelText.right; top: labelText.bottom; topMargin: 2 }
            text: item.detail
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textXs
        }

        HoverHandler { id: hover; cursorShape: Qt.PointingHandCursor }
        TapHandler { onTapped: item.clicked() }
    }

    component SectionTitle: Text {
        width: parent ? parent.width : 0
        topPadding: Theme.sp3
        bottomPadding: Theme.sp1
        leftPadding: Theme.sp2
        color: Theme.textSecondary
        font.family: Theme.fontFamily
        font.pixelSize: Theme.textXs
        font.weight: Font.DemiBold
    }

    Rectangle {
        id: sidebar

        anchors { left: parent.left; top: parent.top; bottom: parent.bottom }
        width: 230
        color: Theme.panel

        Rectangle { anchors { right: parent.right; top: parent.top; bottom: parent.bottom } width: 1; color: Theme.border }

        SearchInput {
            id: search
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.sp2; topMargin: Theme.sp3 }
            placeholder: qsTr("Search Help")
            Keys.onReturnPressed: if (root.results.length > 0) root.go(root.results[0].page)
            Keys.onEscapePressed: text = ""
        }

        Flickable {
            anchors { left: parent.left; right: parent.right; top: search.bottom; bottom: parent.bottom
                      margins: Theme.sp2; topMargin: Theme.sp2 }
            contentHeight: topics.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            QQC.ScrollBar.vertical: QQC.ScrollBar {}

            Column {
                id: topics
                width: parent.width
                spacing: 2

                // Search results replace the topics while there is a query.
                Repeater {
                    model: root.results
                    delegate: SidebarItem {
                        required property var modelData
                        label: modelData.title
                        detail: modelData.snippet
                        selected: root.page === modelData.page
                        onClicked: root.go(modelData.page)
                    }
                }
                Text {
                    visible: search.text.trim() !== "" && root.results.length === 0
                    width: parent.width
                    leftPadding: Theme.sp2
                    text: qsTr("No results")
                    color: Theme.textDisabled
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                }

                SidebarItem {
                    visible: search.text.trim() === ""
                    label: qsTr("Welcome")
                    selected: root.page === "index.md"
                    onClicked: root.go("index.md")
                }
                Repeater {
                    model: search.text.trim() === "" ? Help.sections : []
                    delegate: Column {
                        id: group
                        required property var modelData
                        width: parent.width
                        spacing: 2

                        SectionTitle { text: group.modelData.title; visible: text !== "" }
                        Repeater {
                            model: group.modelData.pages
                            delegate: SidebarItem {
                                required property var modelData
                                label: modelData.title
                                selected: root.page === modelData.page
                                onClicked: root.go(modelData.page)
                            }
                        }
                    }
                }
            }
        }
    }

    // ----------------------------------------------------------------- Page
    Item {
        anchors { left: sidebar.right; right: parent.right; top: parent.top; bottom: parent.bottom }

        Row {
            id: nav
            anchors { left: parent.left; top: parent.top; margins: Theme.sp3 }
            spacing: Theme.sp1
            z: 1

            Button {
                iconName: Icons.caretLeft
                iconOnly: true
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                enabled: root.backStack.length > 0
                Accessible.name: qsTr("Back")
                onClicked: root.back()
            }
            Button {
                iconName: Icons.caretRight
                iconOnly: true
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                enabled: root.forwardStack.length > 0
                Accessible.name: qsTr("Forward")
                onClicked: root.forward()
            }
        }

        // A web link with nowhere to open: the address, to copy.
        Rectangle {
            id: notice
            visible: root.unopened !== ""
            anchors { left: nav.right; right: parent.right; verticalCenter: nav.verticalCenter; leftMargin: Theme.sp3; rightMargin: Theme.sp3 }
            height: visible ? 36 : 0
            radius: Theme.radiusSm
            color: Theme.surfaceVariant
            z: 1

            Text {
                anchors { left: parent.left; right: copyButton.left; leftMargin: Theme.sp3; rightMargin: Theme.sp2; verticalCenter: parent.verticalCenter }
                text: qsTr("No browser to open %1").arg(root.unopened)
                elide: Text.ElideMiddle
                color: Theme.textPrimary
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
            }
            Button {
                id: copyButton
                anchors { right: parent.right; rightMargin: Theme.sp1; verticalCenter: parent.verticalCenter }
                text: qsTr("Copy Address")
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: { Help.copy(root.unopened); root.unopened = "" }
            }
        }

        Flickable {
            id: flick
            anchors { left: parent.left; right: parent.right; top: nav.bottom; bottom: parent.bottom }
            contentHeight: column.height + Theme.sp6
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            QQC.ScrollBar.vertical: QQC.ScrollBar {}

            Item {
                id: column
                // A comfortable line length, centered on wide windows.
                width: Math.min(flick.width - Theme.sp6 * 2, 720)
                x: (flick.width - width) / 2
                height: text.height

                TextEdit {
                    id: text
                    width: parent.width
                    readOnly: true
                    textFormat: TextEdit.RichText
                    wrapMode: TextEdit.Wrap
                    selectByMouse: true
                    baseUrl: Help.baseUrl(root.page)
                    color: Theme.textPrimary
                    selectionColor: Theme.primary
                    selectedTextColor: Theme.textOnPrimary
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textBase
                    Accessible.role: Accessible.Document
                    Accessible.name: root.title
                    onLinkActivated: link => root.followLink(link)

                    HoverHandler {
                        enabled: text.hoveredLink !== ""
                        cursorShape: Qt.PointingHandCursor
                    }
                }
            }
        }

        Text {
            visible: !Help.found
            anchors.centerIn: parent
            width: Math.min(parent.width - Theme.sp6 * 2, 420)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: qsTr("The help pages are not installed. They are in share/freesbee/help under Freesbee's install folder.")
            color: Theme.textSecondary
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
        }
    }
}
