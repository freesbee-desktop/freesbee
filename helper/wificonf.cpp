#include "wificonf.h"

#include <QCryptographicHash>
#include <QHash>
#include <QPasswordDigestor>
#include <QRegularExpression>
#include <QStringDecoder>

#include <algorithm>

namespace Freesbee::Helper::Wifi {

namespace {

// One `network={ … }` block, or the text between blocks.
struct Part
{
    bool network = false;
    QByteArray text;      // the lines, as in the file
    QByteArray ssid;      // network only
    int priority = 0;     // network only
};

QByteArray decodeValue(QByteArray value)
{
    value = value.trimmed();
    // "quoted": the bytes between the first and last quote. Else hex.
    if (value.size() >= 2 && value.startsWith('"') && value.endsWith('"'))
        return value.mid(1, value.size() - 2);
    if (value.startsWith("P\"") && value.endsWith('"') && value.size() >= 3)   // printf-escaped
        return unescape(QString::fromUtf8(value.mid(2, value.size() - 3)));
    return QByteArray::fromHex(value);
}

QList<Part> split(const QByteArray &conf)
{
    QList<Part> parts;
    Part outside;
    Part block;
    bool inBlock = false;
    const QList<QByteArray> lines = conf.split('\n');
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QByteArray &raw = lines[i];
        if (i == lines.size() - 1 && raw.isEmpty())
            break;   // the newline at the end of the file
        const QByteArray line = raw.trimmed();
        if (!inBlock) {
            if (line.startsWith("network=") && line.endsWith('{')) {
                if (!outside.text.isEmpty())
                    parts.append(std::exchange(outside, Part{}));
                inBlock = true;
                block = Part{true, raw + '\n', {}, 0};
            } else {
                outside.text += raw + '\n';
            }
            continue;
        }
        block.text += raw + '\n';
        if (line == "}") {
            inBlock = false;
            parts.append(std::exchange(block, Part{}));
            continue;
        }
        if (line.startsWith('#'))
            continue;
        const qsizetype equals = line.indexOf('=');
        if (equals <= 0)
            continue;
        const QByteArray key = line.left(equals).trimmed();
        const QByteArray value = line.mid(equals + 1);
        if (key == "ssid")
            block.ssid = decodeValue(value);
        else if (key == "priority")
            block.priority = value.trimmed().toInt();
    }
    if (inBlock)   // unterminated: keep it as it was
        outside.text += block.text;
    if (!outside.text.isEmpty())
        parts.append(outside);
    return parts;
}

QByteArray join(const QList<Part> &parts)
{
    QByteArray out;
    for (const Part &part : parts)
        out += part.text;
    return out;
}

// ssid="name" when that reads back the same, else ssid=<hex>.
QByteArray ssidLine(const QByteArray &ssid)
{
    bool plain = true;
    for (const char c : ssid) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u == 0x7f || c == '"' || c == '\\') {
            plain = false;
            break;
        }
    }
    // UTF-8 names are fine quoted; other high bytes go as hex.
    if (plain && !QStringDecoder(QStringDecoder::Utf8).decode(ssid).operator QString().contains(QChar::ReplacementCharacter))
        return "\tssid=\"" + ssid + "\"\n";
    return "\tssid=" + ssid.toHex() + '\n';
}

QByteArray withPriority(const QByteArray &block, int priority)
{
    static const QRegularExpression line(QStringLiteral("^\\s*priority\\s*=.*$"),
                                         QRegularExpression::MultilineOption);
    QString text = QString::fromLatin1(block);
    const QString wanted = QStringLiteral("\tpriority=%1").arg(priority);
    if (line.match(text).hasMatch()) {
        text.replace(line, wanted);
    } else {
        const qsizetype end = text.lastIndexOf(u'}');
        text.insert(text.lastIndexOf(u'\n', end - 1) + 1, wanted + u'\n');
    }
    return text.toLatin1();
}

int signalBars(int level)
{
    if (level < 0) {          // dBm
        if (level >= -60) return 3;
        if (level >= -70) return 2;
        if (level >= -80) return 1;
        return 0;
    }
    // FreeBSD's driver reports RSSI in half dB above the noise floor.
    if (level >= 50) return 3;
    if (level >= 30) return 2;
    if (level >= 16) return 1;
    return 0;
}

} // namespace

bool validSsid(const QByteArray &ssid)
{
    return !ssid.isEmpty() && ssid.size() <= 32 && !ssid.contains('\0') && !ssid.contains('\n');
}

bool validPassphrase(const QString &passphrase)
{
    if (passphrase.size() < 8 || passphrase.size() > 63)
        return false;
    for (const QChar c : passphrase) {
        if (c.unicode() < 0x20 || c.unicode() > 0x7e)
            return false;
    }
    return true;
}

QByteArray pskHex(const QString &passphrase, const QByteArray &ssid)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha1, passphrase.toLatin1(), ssid, 4096, 32)
        .toHex();
}

QList<QByteArray> savedNetworks(const QByteArray &conf)
{
    QList<QByteArray> names;
    for (const Part &part : split(conf)) {
        if (part.network && !part.ssid.isEmpty() && !names.contains(part.ssid))
            names.append(part.ssid);
    }
    return names;
}

QByteArray withNetwork(const QByteArray &conf, const QByteArray &ssid, const QByteArray &psk, bool open)
{
    QList<Part> parts = split(conf);
    int highest = 0;
    bool controlled = false;
    for (const Part &part : std::as_const(parts)) {
        if (part.network)
            highest = std::max(highest, part.priority);
        else if (part.text.contains("ctrl_interface="))
            controlled = true;
    }
    const int priority = highest + 1;

    // A saved network chosen again, with no new key: only preferred.
    if (psk.isEmpty() && !open) {
        for (Part &part : parts) {
            if (part.network && part.ssid == ssid) {
                part.text = withPriority(part.text, priority);
                part.priority = priority;
                return join(parts);
            }
        }
    }

    parts.removeIf([&](const Part &part) { return part.network && part.ssid == ssid; });
    QByteArray block = "network={\n" + ssidLine(ssid);
    if (open)
        block += "\tkey_mgmt=NONE\n";
    else
        block += "\tpsk=" + psk + '\n';
    block += "\tpriority=" + QByteArray::number(priority) + "\n}\n";

    QByteArray out;
    if (!controlled)
        out += "ctrl_interface=/var/run/wpa_supplicant\n";
    out += join(parts);
    if (!out.isEmpty() && !out.endsWith('\n'))
        out += '\n';
    return out + block;
}

QByteArray withoutNetwork(const QByteArray &conf, const QByteArray &ssid)
{
    QList<Part> parts = split(conf);
    parts.removeIf([&](const Part &part) { return part.network && part.ssid == ssid; });
    return join(parts);
}

QByteArray unescape(const QString &text)
{
    const QByteArray in = text.toUtf8();
    QByteArray out;
    for (qsizetype i = 0; i < in.size(); ++i) {
        if (in[i] != '\\' || i + 1 >= in.size()) {
            out += in[i];
            continue;
        }
        const char next = in[i + 1];
        if (next == 'x' && i + 3 < in.size()) {
            bool ok = false;
            const int value = in.mid(i + 2, 2).toInt(&ok, 16);
            if (ok) {
                out += char(value);
                i += 3;
                continue;
            }
        }
        if (next == 'n') { out += '\n'; ++i; continue; }
        if (next == 'r') { out += '\r'; ++i; continue; }
        if (next == 't') { out += '\t'; ++i; continue; }
        if (next == 'e') { out += '\033'; ++i; continue; }
        out += next;   // \\ and \"
        ++i;
    }
    return out;
}

QString displayName(const QByteArray &ssid)
{
    QStringDecoder utf8(QStringDecoder::Utf8);
    const QString name = utf8.decode(ssid);
    if (!utf8.hasError())
        return name;
    return QString::fromLatin1(ssid);
}

QJsonArray parseScanResults(const QString &text)
{
    struct Seen { QByteArray ssid; int level; int bars; bool secure; bool supported; };
    QHash<QByteArray, Seen> best;
    const QStringList lines = text.split(u'\n');
    for (const QString &line : lines) {
        const QStringList fields = line.split(u'\t');
        // bssid, frequency, signal level, flags, ssid
        if (fields.size() < 5 || !fields[0].contains(u':'))
            continue;
        const QByteArray ssid = unescape(fields.mid(4).join(u'\t'));
        if (ssid.isEmpty() || ssid.count('\0') == ssid.size())
            continue;
        const int level = fields[2].toInt();
        const QString flags = fields[3];
        const bool psk = flags.contains(QLatin1String("-PSK"));
        const bool secure = psk || flags.contains(QLatin1String("WPA")) || flags.contains(QLatin1String("WEP"))
                            || flags.contains(QLatin1String("SAE")) || flags.contains(QLatin1String("EAP"));
        // Joinable from Settings: open, or WPA/WPA2 with a passphrase.
        const bool supported = !secure || psk;
        auto it = best.find(ssid);
        if (it == best.end() || level > it->level)
            best.insert(ssid, Seen{ssid, level, signalBars(level), secure, supported});
    }
    QList<Seen> list = best.values();
    std::sort(list.begin(), list.end(), [](const Seen &a, const Seen &b) {
        return a.level != b.level ? a.level > b.level : a.ssid < b.ssid;
    });
    QJsonArray out;
    for (const Seen &seen : std::as_const(list)) {
        out.append(QJsonObject{
            {QStringLiteral("ssid"), QString::fromLatin1(seen.ssid.toHex())},
            {QStringLiteral("name"), displayName(seen.ssid)},
            {QStringLiteral("signal"), seen.bars},
            {QStringLiteral("secure"), seen.secure},
            {QStringLiteral("supported"), seen.supported},
        });
    }
    return out;
}

QJsonObject parseStatus(const QString &text)
{
    QString ssid, state, address;
    const QStringList lines = text.split(u'\n');
    for (const QString &line : lines) {
        const qsizetype equals = line.indexOf(u'=');
        if (equals <= 0)
            continue;
        const QString key = line.left(equals);
        const QString value = line.mid(equals + 1).trimmed();
        if (key == QLatin1String("ssid"))
            ssid = value;
        else if (key == QLatin1String("wpa_state"))
            state = value;
        else if (key == QLatin1String("ip_address"))
            address = value;
    }
    const QByteArray raw = unescape(ssid);
    const bool connected = state == QLatin1String("COMPLETED");
    return {
        {QStringLiteral("ssid"), connected ? QString::fromLatin1(raw.toHex()) : QString()},
        {QStringLiteral("name"), connected ? displayName(raw) : QString()},
        {QStringLiteral("state"), state},
        {QStringLiteral("address"), address},
    };
}

} // namespace Freesbee::Helper::Wifi
