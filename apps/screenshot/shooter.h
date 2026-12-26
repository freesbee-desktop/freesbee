#pragma once

#include <QHash>
#include <functional>
#include <QImage>
#include <QObject>
#include <QQuickImageProvider>
#include <QQuickWindow>
#include <QRectF>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class Capture;
class QJSEngine;
class QQmlEngine;


// What freesbee-screenshot does, for its QML: takes the picture (Capture),
// saves it as a PNG, puts it on the clipboard and says so in a notification.
//
// Modes, from the command line: "screen" (every screen at once:
// Super+Shift+3), "region" (drag over a still picture of the screens:
// Super+Shift+4), "window" (pick an open window), and "toolbar" (all three
// and the options: Super+Shift+5, Print, the app grid).
//
// Options, kept in freesbee's settings ([screenshot]): where to save
// (Pictures/Screenshots, the desktop, or only the clipboard), a timer of 0, 5
// or 10 seconds (toolbar captures only, as on macOS), and whether the pointer
// shows.
class Shooter : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Screenshot)
    QML_SINGLETON

    Q_PROPERTY(QString mode READ mode CONSTANT)
    Q_PROPERTY(bool available READ available CONSTANT)
    Q_PROPERTY(bool canCaptureWindows READ canCaptureWindows CONSTANT)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    // pin() puts windows on layer-shell layers; without it the selection
    // opens full screen.
    Q_PROPERTY(bool layerShell READ layerShell CONSTANT)

    // "screenshots", "desktop" or "clipboard".
    Q_PROPERTY(QString saveTo READ saveTo WRITE setSaveTo NOTIFY optionsChanged)
    Q_PROPERTY(int delay READ delay WRITE setDelay NOTIFY optionsChanged)
    Q_PROPERTY(bool pointer READ pointer WRITE setPointer NOTIFY optionsChanged)
    // Where "screenshots" saves, for the toolbar ("~/Pictures/Screenshots").
    Q_PROPERTY(QString screenshotsFolder READ screenshotsFolderShown CONSTANT)

    // The still pictures of the screens, by screen name (QScreen::name()),
    // shown under the region selection: image://screenshot/screen/<name>.
    Q_PROPERTY(QStringList frozenScreens READ frozenScreens NOTIFY frozenChanged)
    // The open windows for the picker: { id, title, appId, width, height },
    // each shown as image://screenshot/window/<index>.
    Q_PROPERTY(QVariantList windows READ windows NOTIFY windowsChanged)

public:
    static Shooter *instance();
    static Shooter *create(QQmlEngine *, QJSEngine *) { return instance(); }

    // From main(), before the QML loads.
    void setMode(const QString &mode) { m_mode = mode; }
    // Pretend pictures and windows, for screenshots of the interface itself
    // (the smoke test) without a compositor.
    void setDemo(bool demo);
    // Save every picture to this file instead (screen and window modes from
    // the command line); "" uses the options.
    void setFile(const QString &file) { m_file = file; }

    QString mode() const { return m_mode; }
    bool available() const;
    bool canCaptureWindows() const;
    QString error() const { return m_error; }
    bool layerShell() const;
    QString saveTo() const;
    void setSaveTo(const QString &where);
    int delay() const;
    void setDelay(int seconds);
    bool pointer() const;
    void setPointer(bool shown);
    QString screenshotsFolder() const;
    QString screenshotsFolderShown() const;   // "~/Pictures/Screenshots"
    QStringList frozenScreens() const { return m_frozen.keys(); }
    QVariantList windows() const;

    // Every screen; with `timer`, after the delay. Then finished().
    Q_INVOKABLE void captureScreens(bool timer);
    // Still pictures of the screens for the selection; false when it failed.
    Q_INVOKABLE bool freeze();
    // The part `rect` of the screen `screen`, in the coordinates of a view
    // `viewSize` big showing all of it. With `timer`, after the delay, from a
    // new picture. Then finished().
    Q_INVOKABLE void captureRegion(const QString &screen, const QRectF &rect, const QSizeF &viewSize, bool timer);
    // The windows and their pictures, for the picker; false when none.
    Q_INVOKABLE bool loadWindows();
    // The window at `index` in windows(); with `timer`, a new picture after
    // the delay. Then finished().
    Q_INVOKABLE void captureWindow(int index, bool timer);
    // Puts a window on a layer-shell layer before it shows: the selection
    // and the picker cover their screen (`fill`), the toolbar floats at the
    // bottom. Does nothing without layer-shell (the window opens as usual).
    Q_INVOKABLE void pin(QQuickWindow *window, bool fill);
    Q_INVOKABLE void quit();

    // The still picture of a screen; with one screen, that one whatever its
    // name (Qt and the compositor could name it differently).
    QImage frozen(const QString &screen) const;
    QImage window(int index) const;

signals:
    void errorChanged();
    void optionsChanged();
    void frozenChanged();
    void windowsChanged();
    // Saved (or failed, with error set): the interface can go.
    void finished();

private slots:
    // A button of our notification: open the picture or its folder.
    void onAction(uint id, const QString &action);

private:
    explicit Shooter(QObject *parent = nullptr);
    Capture *capture();
    void fail(const QString &error);
    // Saves the pictures and copies the first, notifies, and decides when to
    // quit (after the clipboard is taken, as wl-copy does).
    void deliver(const QList<QImage> &images);
    void notify(const QStringList &files, bool copied);
    void notifyError(const QString &error);
    void after(bool timer, const std::function<void()> &step);

    Capture *m_capture = nullptr;
    QString m_mode = QStringLiteral("toolbar");
    QString m_file;
    QString m_error;
    bool m_demo = false;
    QHash<QString, QImage> m_frozen;
    struct Window
    {
        QString id;
        QString title;
        QString appId;
        QImage image;
    };
    QList<Window> m_windows;
    uint m_notification = 0;
    QStringList m_saved;
};

// image://screenshot/screen/<name> and image://screenshot/window/<index>.
class ShotProvider : public QQuickImageProvider
{
public:
    ShotProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
