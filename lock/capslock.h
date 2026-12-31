#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QKeyEvent;

// Whether Caps Lock is on, for the lock screen's password field: a typo in
// capitals is a failed unlock you only see afterwards. Qt has no API for it;
// this watches every key event the application gets.
//
// On Wayland each key event carries the compositor's modifiers, locked ones
// included (Qt Wayland's nativeModifiers: depressed | latched | locked), and
// Lock is always xkb's second modifier: the answer is there from the first
// key, Caps Lock itself or Shift. Elsewhere a letter's case against Shift
// tells it, from the first letter. Unknown (off) until a key is pressed.
class CapsLock : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool on READ on NOTIFY changed)
    // For the preview and screenshots: on, without a keyboard.
    Q_PROPERTY(bool sample READ sample WRITE setSample NOTIFY changed)

public:
    explicit CapsLock(QObject *parent = nullptr);

    bool on() const { return m_sample || m_on; }
    bool sample() const { return m_sample; }
    void setSample(bool sample);

    // What a key event says about Caps Lock: 1 on, 0 off, -1 nothing (a
    // key without letters, outside Wayland). nativeModifiers tells whether
    // its modifiers are the compositor's.
    static int fromKey(const QKeyEvent *event, bool nativeModifiers);

signals:
    void changed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool m_native = false;
    bool m_on = false;
    bool m_sample = false;
};
