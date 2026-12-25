#include "keyboardlayouts.h"

#include <QCollator>
#include <QFile>
#include <QStandardPaths>

#include <algorithm>

KeyboardLayouts::KeyboardLayouts(QObject *parent)
    : QObject(parent)
{
    const QString path = QStandardPaths::locate(QStandardPaths::GenericDataLocation,
                                                QStringLiteral("X11/xkb/rules/evdev.lst"));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    // Sections start with "! layout", "! variant"…; entries are
    // "  br              Portuguese (Brazil)" and
    // "  nodeadkeys      br: Portuguese (Brazil, no dead keys)".
    QString section;
    struct Item { QString layout, variant, name; };
    QList<Item> items;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(u'\n');
    for (const QString &line : lines) {
        if (line.startsWith(u'!')) {
            section = line.mid(1).trimmed();
            continue;
        }
        const QString entry = line.trimmed();
        if (entry.isEmpty())
            continue;
        const qsizetype space = entry.indexOf(u' ');
        if (space <= 0)
            continue;
        const QString code = entry.left(space);
        QString rest = entry.mid(space).trimmed();
        if (section == QLatin1String("layout")) {
            items << Item{code, QString(), rest};
        } else if (section == QLatin1String("variant")) {
            const qsizetype colon = rest.indexOf(QLatin1String(": "));
            if (colon <= 0)
                continue;
            items << Item{rest.left(colon), code, rest.mid(colon + 2)};
        }
    }

    // By layout ("Portuguese (Brazil)"), the layout itself before its
    // variants, then the variants by name.
    QHash<QString, QString> layoutNames;
    for (const Item &item : std::as_const(items)) {
        if (item.variant.isEmpty())
            layoutNames.insert(item.layout, item.name);
    }
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(items.begin(), items.end(), [&](const Item &a, const Item &b) {
        const int byLayout = collator.compare(layoutNames.value(a.layout, a.name), layoutNames.value(b.layout, b.name));
        if (byLayout != 0)
            return byLayout < 0;
        if (a.variant.isEmpty() != b.variant.isEmpty())
            return a.variant.isEmpty();
        return collator.compare(a.name, b.name) < 0;
    });
    for (const Item &item : std::as_const(items)) {
        const QString id = item.variant.isEmpty() ? item.layout : item.layout + u':' + item.variant;
        m_names.insert(id, item.name);
        m_all << QVariantMap{
            {QStringLiteral("id"), id},
            {QStringLiteral("layout"), item.layout},
            {QStringLiteral("variant"), item.variant},
            {QStringLiteral("name"), item.name},
        };
    }
}

QString KeyboardLayouts::name(const QString &layout, const QString &variant) const
{
    const QString id = variant.isEmpty() ? layout : layout + u':' + variant;
    return m_names.value(id, variant.isEmpty() ? layout : layout + QStringLiteral(" (") + variant + u')');
}
