#pragma once

#include <QByteArray>
#include <QImage>
#include <QList>
#include <QObject>
#include <QString>

#include <memory>

// Takes pictures of the screens and of windows from the compositor, and puts
// a PNG on the clipboard, over a Wayland connection of its own (apart from
// Qt's), so each step can wait for its answer:
//
// - ext-image-copy-capture-v1, with ext-image-capture-source-v1's output and
//   foreign-toplevel sources: a screen or a window, into shared memory;
// - ext-foreign-toplevel-list-v1: the open windows, to pick one;
// - ext-data-control-v1: the clipboard without a focused window of ours
//   (Super+Shift+3 opens no window at all).
//
// labwc 0.9 and later (wlroots 0.19) offer all of them. Outside such a
// compositor, available() is false and error() says why.
class Capture : public QObject
{
    Q_OBJECT

public:
    struct Screen
    {
        QString name;   // the output's name ("eDP-1"), as QScreen::name()
        QImage image;   // upright, in the output's pixels
    };
    struct Window
    {
        QString id;     // ext-foreign-toplevel-list's identifier
        QString title;
        QString appId;
    };

    explicit Capture(QObject *parent = nullptr);
    ~Capture() override;

    bool available() const;          // screens can be captured
    bool canCaptureWindows() const;
    bool canCopy() const;
    QString error() const;

    // Every screen, with the pointer drawn in when `pointer`.
    QList<Screen> captureScreens(bool pointer);
    // The open windows, in the compositor's order (oldest first).
    QList<Window> windows();
    // One window, without what covers it; null when it closed or failed.
    QImage captureWindow(const QString &id);

    // Puts `png` on the clipboard (image/png) and serves it to programs that
    // paste it, from Qt's event loop, until another program takes the
    // clipboard: then copyEnded().
    bool copy(const QByteArray &png);

    // Public only so the C listeners in capture.cpp can name it.
    struct Private;

signals:
    void copyEnded();

private:
    std::unique_ptr<Private> d;
};
