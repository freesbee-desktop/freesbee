pragma Singleton
import QtQuick
import Mahina

// The freesbee theme, applied on top of Mahina.
// Colors come from the interface mockup. Mahina's Theme.load() takes colors
// and fonts only; radii and spacing stay Mahina's.
QtObject {
    // freesbee's own colors, for what Mahina does not cover (logo, shell).
    readonly property color navy: "#14283D"
    readonly property color honey: "#F5B700"
    readonly property color coral: "#E5533D"
    readonly property color offWhite: "#F5F5F2"

    // Depth: what lifts menus, popovers and dialogs off what is behind them,
    // with ElevationShadow.
    // The hairline round a raised surface stays quiet: the shadow separates
    // the layers, the edge only finishes them.
    readonly property color edge: Theme.dark ? Qt.rgba(1, 1, 1, 0.12)
                                             : Qt.rgba(14 / 255, 26 / 255, 39 / 255, 0.10)
    // A shadow barely shows on navy, so in dark mode a raised surface is also
    // a half step lighter than Theme.surface (with LitEdge). Only half: the
    // tiles inside them are Theme.surfaceVariant, and must stay apart.
    readonly property color raised: Theme.dark ? "#1D2838" : Theme.surface

    // The plate of Freesbee's app icons: the guidelines' #1B3552, a step
    // lighter in dark mode, where #1B3552 sinks into the grid and the bar.
    // AppIcon loads the art through image://freesbee-plate there.
    readonly property color plate: Theme.dark ? "#24456B" : "#1B3552"

    // Glyph sizes (Icon { size }), one job each. Any other number fails
    // tools/ci/icon-sizes.py. App, folder and file icons are art, drawn in
    // proportion to their own size, and are not glyphs.
    readonly property int iconXs: 12    // badges, breadcrumb separators
    readonly property int iconSm: 16    // menus, lists, sidebars, the bar's status
    readonly property int iconMd: 20    // buttons, title bar buttons
    readonly property int iconLg: 24    // toolbars, empty states
    readonly property int iconXl: 32    // dialogs, headers
    readonly property int iconHero: 40  // an empty page's one big glyph

    readonly property var tokens: ({
        primary: "#14283D",
        primaryHover: "#1D3B5C",
        primaryActive: "#0E1A27",
        primarySubtle: "#E1E8F0",
        textOnPrimary: "#FFFFFF",
        success: "#2E7D3E",
        warning: "#B86E08",
        error: "#C4391F",
        info: "#2F6FDE",
        successSubtle: "#DFF1E4",
        warningSubtle: "#FDF0D5",
        errorSubtle: "#FBE3DE",
        infoSubtle: "#E1EAFB",
        fontFamily: "Inter Variable",
        fontFamilyMono: "JetBrains Mono",
        light: {
            background: "#F5F5F2",
            panel: "#F4F5F7",
            surface: "#FFFFFF",
            surfaceVariant: "#F1F2F4",
            hover: "#E8EAEE",
            overlay: "#990B141F",
            border: "#E4E6EA",
            borderStrong: "#C9CED6",
            textPrimary: "#1F2933",
            textSecondary: "#4A5462",
            textDisabled: "#9AA3AE",
            shadowColor: "#330E1A27"
        },
        dark: {
            background: "#0E1A27",
            panel: "#141A22",
            surface: "#1A2433",
            surfaceVariant: "#223044",
            hover: "#2A3A50",
            overlay: "#CC000000",
            border: "#2A323D",
            borderStrong: "#3E4A5A",
            textPrimary: "#EEF1F4",
            textSecondary: "#AEB7C2",
            textDisabled: "#6B7480",
            shadowColor: "#66000000"
        }
    })

    // Mahina has one primary color for both modes, and navy disappears on the
    // dark panels, so the primary set is swapped with the mode: navy in light
    // mode, honey in dark mode.
    readonly property var accentLight: ({
        primary: "#14283D",
        primaryHover: "#1D3B5C",
        primaryActive: "#0E1A27",
        primarySubtle: "#E1E8F0",
        textOnPrimary: "#FFFFFF"
    })

    readonly property var accentDark: ({
        primary: "#F5B700",
        primaryHover: "#FFC933",
        primaryActive: "#D9A200",
        primarySubtle: "#2A3A50",
        textOnPrimary: "#14283D"
    })

    // Motion: how long panels, menus and the app grid take to appear and to
    // go. Short, so frequent tasks never wait. Settings → Appearance →
    // Reduce motion (appearance/reduceMotion) makes them appear at once.
    readonly property bool reduceMotion: FreesbeeSettings.revision >= 0
                                         && FreesbeeSettings.value("appearance/reduceMotion", false)
    readonly property int motionIn: reduceMotion ? 0 : 180
    readonly property int motionOut: reduceMotion ? 0 : 120

    property bool applied: false

    // Dark mode follows FreesbeeSettings (quick settings, later Settings →
    // Appearance), in the shell and in every app, as it changes. The desktop
    // preview turns this off to choose the mode itself and leave the user's
    // file alone.
    property bool followSettings: true

    // Switches dark mode: saved for everyone, or only here when not following.
    function setDark(dark) {
        if (followSettings)
            FreesbeeSettings.darkMode = dark
        else
            Theme.dark = dark
    }

    property Connections _settingsWatcher: Connections {
        target: FreesbeeSettings
        enabled: followSettings
        function onDarkModeChanged() {
            Theme.dark = FreesbeeSettings.darkMode
        }
    }

    property Connections _modeWatcher: Connections {
        target: Theme
        function onDarkChanged() {
            Theme.load(Theme.dark ? accentDark : accentLight)
        }
    }

    // Light mode is freesbee's default (Mahina starts with Theme.dark false);
    // dark mode is opt-in, saved in FreesbeeSettings.
    // Safe to call more than once; only the first call loads the theme.
    function apply() {
        if (applied)
            return
        Theme.load(tokens)
        if (followSettings)
            Theme.dark = FreesbeeSettings.darkMode
        Theme.load(Theme.dark ? accentDark : accentLight)
        applied = true
    }
}
