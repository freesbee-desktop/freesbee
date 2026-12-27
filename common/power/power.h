#pragma once

#include <QString>

// Battery, charger and screen brightness, read straight from FreeBSD: cheap
// enough to call every couple of seconds. Outside FreeBSD, and on machines
// without the device, every value reads as unavailable (-1, false).
namespace Freesbee::Power {

// When nobody uses the computer (settings.ini, group power), in minutes, 0
// being never: the shell acts on these (Idle) and Settings → Energy shows
// them. On battery and plugged in (a computer without a battery counts as
// plugged in).
namespace Idle {
constexpr auto displayOffBatteryKey = "power/displayOffBattery";
constexpr auto displayOffACKey = "power/displayOffAC";
constexpr auto suspendBatteryKey = "power/suspendBattery";
constexpr auto suspendACKey = "power/suspendAC";
constexpr auto lockOnDisplayOffKey = "power/lockOnDisplayOff";
constexpr int displayOffBattery = 5;
constexpr int displayOffAC = 10;
// Suspend is off until chosen: it does not wake well on every laptop.
constexpr int suspendBattery = 0;
constexpr int suspendAC = 0;
constexpr bool lockOnDisplayOff = true;
} // namespace Idle

struct Battery
{
    int percent = -1;        // charge; -1: no battery (hw.acpi.battery.life)
    bool onAC = false;       // plugged in (hw.acpi.acline)
    bool charging = false;   // plugged in and charging, as ACPI says (hw.acpi.battery.state)
    int minutesLeft = -1;    // on battery, as ACPI estimates it; -1: unknown
};

Battery battery();
// battery() from the sysctl values: hw.acpi.battery.life, hw.acpi.acline,
// hw.acpi.battery.state (-1: unknown) and hw.acpi.battery.time.
Battery batteryFromAcpi(int life, int acline, int state, int minutes);

// Screen brightness in percent, or -1 without a backlight(9) device this
// user may change (it needs the video group).
int brightness();
// Sets it (5..100: never all the way to black). False when it could not.
bool setBrightness(int percent);

// Whether this user may suspend (/dev/acpi: the operator group).
bool canSuspend();

// The battery's capacity now against its design, in percent, from the text
// acpiconf -i prints ("Design capacity: 5000 mWh", "Last full capacity: …");
// -1 when the text does not give both.
int batteryHealth(const QString &acpiconfOutput);

} // namespace Freesbee::Power
