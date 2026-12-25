#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// The keyboard layouts XKB knows, from xkeyboard-config's rules file
// (share/X11/xkb/rules/evdev.lst), for Settings → Keyboard. Names are the
// file's (English).
class KeyboardLayouts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Every layout and variant, sorted by name: id ("br" or "br:nodeadkeys"),
    // layout, variant, name ("Portuguese (Brazil, no dead keys)").
    Q_PROPERTY(QVariantList all READ all CONSTANT)

public:
    explicit KeyboardLayouts(QObject *parent = nullptr);

    QVariantList all() const { return m_all; }
    // The name of a layout and variant ("" variant: the layout itself); the
    // codes themselves when unknown.
    Q_INVOKABLE QString name(const QString &layout, const QString &variant = {}) const;

private:
    QVariantList m_all;
    QHash<QString, QString> m_names;  // "br" / "br:nodeadkeys" → name
};
