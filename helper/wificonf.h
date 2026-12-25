#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

// Wi-Fi for freesbee-helperd: editing wpa_supplicant.conf(5) and reading
// wpa_cli(8)'s answers. Text in, text out: nothing here touches a file or runs
// a program, so it can be tested anywhere.
namespace Freesbee::Helper::Wifi {

// A network name as raw bytes (SSIDs are 0..32 bytes, not always UTF-8).
bool validSsid(const QByteArray &ssid);
// A WPA passphrase: 8..63 printable ASCII characters.
bool validPassphrase(const QString &passphrase);

// The 256-bit key wpa_supplicant derives from a passphrase (PBKDF2-SHA1, the
// SSID as salt, 4096 rounds), as 64 hex digits: written instead of the
// passphrase, so the file never holds the password itself.
QByteArray pskHex(const QString &passphrase, const QByteArray &ssid);

// The networks saved in a configuration, in file order.
QList<QByteArray> savedNetworks(const QByteArray &conf);

// The configuration with `ssid` saved (replacing a block for the same name)
// and preferred over every other network (highest priority). `psk` is the
// hex key, or empty for an open network. When `psk` is empty and the network
// is already saved, its block is kept and only its priority raised.
// Adds a ctrl_interface line when there is none, so wpa_cli can reach it.
QByteArray withNetwork(const QByteArray &conf, const QByteArray &ssid, const QByteArray &psk, bool open);

// The configuration without any block for `ssid`.
QByteArray withoutNetwork(const QByteArray &conf, const QByteArray &ssid);

// wpa_cli scan_results → [{ ssid, signal (0..3), secure, supported }],
// one per name (the strongest), strongest first; hidden networks left out.
QJsonArray parseScanResults(const QString &text);

// wpa_cli status → { ssid, state, address } ("" when not connected).
QJsonObject parseStatus(const QString &text);

// wpa_cli prints names with \xNN, \\ and \" escapes; the raw bytes.
QByteArray unescape(const QString &text);

// SSID bytes as shown to the user (UTF-8 when it is, else Latin-1).
QString displayName(const QByteArray &ssid);

} // namespace Freesbee::Helper::Wifi
