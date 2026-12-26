#!/bin/sh
# Real screenshots under labwc with no screen (wlroots' headless backend):
# checks freesbee-screenshot against a real compositor, which the smoke test
# (offscreen, made-up pictures) cannot. Takes the whole screen and the
# calculator's window, and checks both are PNG pictures.
#
#   tools/ci/capture.sh <build-dir> <output-dir>
set -eu

build=$(cd "${1:-build}" && pwd)
out=$(mkdir -p "${2:-capture}" && cd "${2:-capture}" && pwd)
screenshot="$build/apps/screenshot/freesbee-screenshot"
calculator="$build/apps/calculator/freesbee-calculator"

if [ ! -x "$screenshot" ]; then
    echo "skip capture: freesbee-screenshot was not built"
    exit 0
fi
command -v labwc >/dev/null 2>&1 || { echo "FAIL capture: labwc is not installed"; exit 1; }

export XDG_RUNTIME_DIR=$(mktemp -d)
chmod 700 "$XDG_RUNTIME_DIR"
export WLR_BACKENDS=headless WLR_RENDERER=pixman WLR_LIBINPUT_NO_DEVICES=1
export WLR_HEADLESS_OUTPUTS=1

# labwc's own defaults: no Freesbee shell, just the compositor.
config=$(mktemp -d)
printf '<?xml version="1.0"?>\n<labwc_config><core><gap>0</gap></core></labwc_config>\n' >"$config/rc.xml"

session="$config/session.sh"
cat >"$session" <<SCRIPT
#!/bin/sh
QT_QPA_PLATFORM=wayland "$calculator" &
app=\$!
sleep 4
"$screenshot" screen --file "$out/screen.png"; echo "screen: \$?" >"$out/status"
"$screenshot" window --app-id freesbee-calculator --file "$out/window.png"; echo "window: \$?" >>"$out/status"
kill \$app
SCRIPT
chmod +x "$session"

timeout 60 labwc -C "$config" -S "$session" >"$out/labwc.log" 2>&1 || true
cat "$out/status" 2>/dev/null || true

failed=0
for shot in screen window; do
    info=$(file "$out/$shot.png" 2>/dev/null || true)
    case "$info" in
    *"PNG image data"*) echo "ok   capture-$shot: ${info#*: }" ;;
    *) echo "FAIL capture-$shot: no picture"; failed=1 ;;
    esac
done
[ $failed = 0 ] || { echo "--- labwc"; tail -40 "$out/labwc.log"; }
rm -rf "$config"
exit $failed
