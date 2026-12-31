#pragma once

#include <QString>

// The main volume, mute and the output device, from FreeBSD's sound(4):
// the OSS mixer (/dev/mixer) and /dev/sndstat. For the shell's quick
// settings and Settings › Sound. Outside FreeBSD, and without a sound
// device, everything reads as unavailable.
namespace Freesbee::Sound::Mixer {

// Percent, the louder of left and right; -1 without a mixer.
int volume();
bool setVolume(int percent);
// The kernel's mute (FreeBSD 14 and later, as `mixer vol.mute`): 1 or 0;
// -1 when there is none.
int muted();
bool setMuted(bool muted);

// The default output device's name ("Realtek ALC257 (Analog)"), or "".
QString outputName();
// outputName() from /dev/sndstat's text: the line marked "default", its
// description without hardware ids ("(0x10ec0257)").
QString outputNameFromSndstat(const QString &sndstat);

} // namespace Freesbee::Sound::Mixer
