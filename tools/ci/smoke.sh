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

preview="$build/tools/desktop-preview/freesbee-preview"
run desktop          "$preview"
run desktop-dark     "$preview" --dark
run app-grid         "$preview" --app-grid
run quick-settings   "$preview" --quick-settings --dark
run text-editor-menu "$preview" --text-editor --menu File
run show-desktop     "$preview" --show-desktop
run calculator       "$build/apps/calculator/freesbee-calculator"
run hello            "$build/examples/hello-freesbee/hello-freesbee"

exit $failed
