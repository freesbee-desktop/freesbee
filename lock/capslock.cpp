#include "capslock.h"

#include <QGuiApplication>
#include <QKeyEvent>

namespace {
// xkb's core modifiers have fixed indices: Shift 0, Lock 1, Control 2...
constexpr quint32 xkbLock = 1u << 1;
}

CapsLock::CapsLock(QObject *parent)
    : QObject(parent)
    , m_native(QGuiApplication::platformName().startsWith(QLatin1String("wayland")))
{
    qApp->installEventFilter(this);
}

void CapsLock::setSample(bool sample)
{
    if (sample == m_sample)
        return;
    m_sample = sample;
    emit changed();
}

int CapsLock::fromKey(const QKeyEvent *event, bool nativeModifiers)
{
    if (nativeModifiers)
        return (event->nativeModifiers() & xkbLock) ? 1 : 0;
    const QString text = event->text();
    if (text.size() != 1 || !text.at(0).isLetter() || text.toUpper() == text.toLower())
        return -1;
    const bool upper = text.at(0).isUpper();
    const bool shift = event->modifiers() & Qt::ShiftModifier;
    return upper != shift ? 1 : 0;
}

void CapsLock::feed(const QKeyEvent *event)
{
    if (event->key() == Qt::Key_CapsLock) {
        if (event->isAutoRepeat())
            return;
        if (event->type() == QEvent::KeyPress) {
            // Outside Wayland, what was known before.
            m_pressedLocked = m_native ? fromKey(event, true) : int(m_on);
        } else if (m_pressedLocked >= 0) {
            set(!m_pressedLocked);
            m_pressedLocked = -1;
        }
        return;
    }
    const int state = fromKey(event, m_native);
    if (state >= 0)
        set(state);
}

void CapsLock::set(bool on)
{
    if (on == m_on)
        return;
    m_on = on;
    emit changed();
}

bool CapsLock::eventFilter(QObject *watched, QEvent *event)
{
    // A key reaches the window, then the item: the window is enough.
    if ((event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) && watched->isWindowType())
        feed(static_cast<QKeyEvent *>(event));
    return QObject::eventFilter(watched, event);
}
