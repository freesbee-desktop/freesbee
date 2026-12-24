#pragma once

#include <QList>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <memory>

// The open windows of every app, from the compositor (wlr-foreign-toplevel-
// management, which labwc implements): their app id, title and state, and
// requests to focus, minimize, maximize and close them.
//
// Outside a compositor that offers the protocol (the desktop preview,
// offscreen) `available` is false and the list stays empty.
class Windows : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    // One map per window, in the order they opened: id (for the requests
    // below), appId, title, activated, minimized, maximized.
    Q_PROPERTY(QVariantList windows READ windows NOTIFY windowsChanged)
    // App ids with at least one window, in the order they first opened.
    Q_PROPERTY(QStringList appIds READ appIds NOTIFY windowsChanged)
    // The focused window; activeId is -1 and the strings empty when none is.
    Q_PROPERTY(int activeId READ activeId NOTIFY windowsChanged)
    Q_PROPERTY(QString activeAppId READ activeAppId NOTIFY windowsChanged)
    Q_PROPERTY(QString activeTitle READ activeTitle NOTIFY windowsChanged)
    Q_PROPERTY(bool activeMaximized READ activeMaximized NOTIFY windowsChanged)
    // True after showDesktop() minimized the windows, until they come back.
    Q_PROPERTY(bool desktopShown READ desktopShown NOTIFY desktopShownChanged)

public:
    explicit Windows(QObject *parent = nullptr);
    ~Windows() override;

    bool available() const;
    QVariantList windows() const;
    QStringList appIds() const;
    int activeId() const;
    QString activeAppId() const;
    QString activeTitle() const;
    bool activeMaximized() const;
    bool desktopShown() const { return m_desktopShown; }

    Q_INVOKABLE void activate(int id);
    Q_INVOKABLE void minimize(int id);
    Q_INVOKABLE void toggleMaximize(int id);
    Q_INVOKABLE void close(int id);

    // The bottom bar's app icons: an app whose window has focus is minimized;
    // otherwise its most recently used window comes forward. Returns false
    // when the app has no window (the caller launches it then).
    Q_INVOKABLE bool activateApp(const QString &appId);

    // Show Desktop: minimizes every window; a second call brings back the
    // ones it minimized. Focusing or opening a window ends it.
    Q_INVOKABLE void toggleShowDesktop();

signals:
    void availableChanged();
    void windowsChanged();
    void desktopShownChanged();

private:
    struct Private;
    std::unique_ptr<Private> d;
    bool m_desktopShown = false;
    QList<int> m_hidden;  // minimized by Show Desktop

    void update();
    void setDesktopShown(bool shown);
};
