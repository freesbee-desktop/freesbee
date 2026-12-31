#!/bin/sh
# Smoke test: start every executable offscreen, let it save screenshots
# (FREESBEE_SCREENSHOT) and fail on QML errors or a missing screenshot.
#
#   tools/ci/smoke.sh <build-dir> <screenshot-dir>
set -eu

build=${1:-build}
shots=${2:-shots}

export QT_QPA_PLATFORM=offscreen
export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-$(mktemp -d)}"
chmod 700 "$XDG_RUNTIME_DIR"

# Lines that mean the QML did not load or misbehaves.
errors='\.qml:[0-9]+|ReferenceError|TypeError|Binding loop|Cannot assign|is not a type|failed to load|module .* is not installed'

failed=0

run() {
    name=$1; shift
    dir="$shots/$name"
    mkdir -p "$dir"
    log="$dir/output.log"
    if ! FREESBEE_SCREENSHOT="$dir" timeout 60 "$@" >"$log" 2>&1; then
        echo "FAIL $name: exited with an error"; cat "$log"; failed=1; return
    fi
    if grep -Eq "$errors" "$log"; then
        echo "FAIL $name: QML errors"; grep -E "$errors" "$log"; failed=1; return
    fi
    if ! ls "$dir"/*.png >/dev/null 2>&1; then
        echo "FAIL $name: no screenshot"; cat "$log"; failed=1; return
    fi
    echo "ok   $name"
}

preview="$build/tools/desktop-preview/freesbee-desktop-preview"
run desktop          "$preview"
run desktop-dark     "$preview" --dark
run app-grid         "$preview" --app-grid
run quick-settings   "$preview" --quick-settings --dark
run text-editor-menu "$preview" --text-editor --menu File
run show-desktop     "$preview" --show-desktop
run system-menu      "$preview" --system-menu
run tray-menu        "$preview" --tray-menu --dark
run power-dialog     "$preview" --power-dialog
run lock-screen      "$preview" --lock-screen
run notifications    "$preview" --notifications --dark
run calendar         "$preview" --calendar
run battery-warning  "$preview" --battery-warning
run calculator       "$build/apps/calculator/freesbee-calculator"

# Files on a folder of its own, so the screenshot is the same everywhere.
folder=$(mktemp -d)
mkdir -p "$folder/Projects"
printf 'notes\n' > "$folder/notes.txt"
printf '%%PDF-1.4\n' > "$folder/paper.pdf"
run files            env HOME="$folder" "$build/apps/filemanager/freesbee-filemanager" "$folder"
rm -rf "$folder"
# Settings, one run per page, on a home of its own (it never writes there
# unless a setting is changed).
home=$(mktemp -d)
for page in wifi network appearance wallpaper desktop displays sound energy keyboard language mouse apps datetime updates about freebsd; do
    run "settings-$page" env HOME="$home" XDG_CONFIG_HOME="$home/.config" \
        "$build/apps/settings/freesbee-settings" "$page"
done
# Network with sample ports (a cable connected, a USB adapter without one).
run settings-network-sample env HOME="$home" XDG_CONFIG_HOME="$home/.config" \
    FREESBEE_NETWORK_SAMPLE="$PWD/apps/settings/tests/network-sample" \
    "$build/apps/settings/freesbee-settings" network
rm -rf "$home"
# Packages with a stand-in for pkg(8): a few packages, foot installed.
data=$(mktemp -d)
mkdir -p "$data/applications"
printf '[Desktop Entry]\nType=Application\nName=Foot\nExec=sh\nIcon=foot\n' > "$data/applications/foot.desktop"
for page in discover installed vlc; do
    run "packages-$page" env XDG_DATA_HOME="$data/none" XDG_DATA_DIRS="$data" \
        FREESBEE_PKG="$PWD/apps/packages/tests/fake-pkg" "$build/apps/packages/freesbee-packages" "$page"
done
rm -rf "$data"
run help             "$build/apps/help/freesbee-help"
run help-page        "$build/apps/help/freesbee-help" topics/shortcuts.md
run hello            "$build/examples/hello-freesbee/hello-freesbee"

# The real shell with its app grid open, reading .desktop files: the ones of
# the apps built here, plus one whose program is missing (must not show up).
data=$(mktemp -d)
mkdir -p "$data/applications" "$data/icons/hicolor/scalable/apps"
cp apps/calculator/freesbee-calculator.desktop examples/hello-freesbee/hello-freesbee.desktop "$data/applications/"
cp apps/calculator/freesbee-calculator.svg examples/hello-freesbee/hello-freesbee.svg "$data/icons/hicolor/scalable/apps/"
printf '[Desktop Entry]\nType=Application\nName=Missing\nExec=freesbee-missing-program\n' > "$data/applications/missing.desktop"
run shell-app-grid env XDG_DATA_HOME="$data/none" XDG_DATA_DIRS="$data" \
    PATH="$build/apps/calculator:$build/examples/hello-freesbee:$PATH" \
    "$build/shell/freesbee-shell" --app-grid
rm -rf "$data"

# One Help window: a second launch hands its page to the first and exits
# (it would stay open, and time out, if it opened a window of its own).
"$build/apps/help/freesbee-help" >/dev/null 2>&1 &
first=$!
sleep 2
if timeout 10 "$build/apps/help/freesbee-help" calculator && kill -0 "$first" 2>/dev/null; then
    echo "ok   single-window"
else
    echo "FAIL single-window: a second Help did not hand over to the first"; failed=1
fi
kill "$first" 2>/dev/null || true

# Screenshot: its toolbar, the selection and the window picker, with made-up
# pictures (FREESBEE_SCREENSHOT turns on its demo); built when wayland-client
# and wayland-scanner were found.
screenshot="$build/apps/screenshot/freesbee-screenshot"
if [ -x "$screenshot" ]; then
    home=$(mktemp -d)
    for mode in toolbar region window; do
        run "screenshot-$mode" env HOME="$home" XDG_CONFIG_HOME="$home/.config" "$screenshot" "$mode"
    done
    rm -rf "$home"
fi

run shell-quick-settings "$build/shell/freesbee-shell" --quick-settings
run shell-calendar       "$build/shell/freesbee-shell" --calendar
run shell-workspace-popup "$build/shell/freesbee-shell" --workspace-popup

# In Brazilian Portuguese, when the translations were built (qt6-tools): the
# desktop, Settings and a help page (from docs/user/pt_BR).
if [ -f "$build/translations/freesbee_pt_BR.qm" ]; then
    home=$(mktemp -d)
    run pt_BR-desktop  env LANG=pt_BR.UTF-8 "$preview" --app-grid
    run pt_BR-settings env LANG=pt_BR.UTF-8 HOME="$home" XDG_CONFIG_HOME="$home/.config" \
        "$build/apps/settings/freesbee-settings" about
    run pt_BR-help     env LANG=pt_BR.UTF-8 "$build/apps/help/freesbee-help" topics/shortcuts.md
    rm -rf "$home"
fi

exit $failed
