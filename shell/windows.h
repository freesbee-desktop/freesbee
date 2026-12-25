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
// It also keeps track of the workspace each window is on, which the protocol
// does not say (labwc has no protocol for it yet; notes: labwc). A window
// belongs to the workspace it opened on, and moves to the current workspace
// whenever it gets focus there. labwc focuses a window when switching to its
// workspace and when sending it to another one (SendToDesktop follows by
// default), so this holds unless a window is sent away without following.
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
    // below), appId, title, activated, minimized, maximized, workspace
    // (index, or -1 when not known).
    Q_PROPERTY(QVariantList windows READ windows NOTIFY windowsChanged)
    // App ids with at least one window on the current workspace, in the order
    // they first opened.
    Q_PROPERTY(QStringList appIds READ appIds NOTIFY windowsChanged)
    // Index of the current workspace (set from Workspaces), or -1.
    Q_PROPERTY(int currentWorkspace READ currentWorkspace WRITE setCurrentWorkspace NOTIFY windowsChanged)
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
    int currentWorkspace() const { return m_workspace; }
    void setCurrentWorkspace(int index);

    Q_INVOKABLE void activate(int id);
    Q_INVOKABLE void minimize(int id);
    Q_INVOKABLE void toggleMaximize(int id);
    Q_INVOKABLE void close(int id);

    // The bottom bar's app icons: an app whose window has focus is minimized;
    // otherwise its most recently used window on this workspace comes
    // forward. Returns false when the app has no window here (the caller
    // launches it then).
    Q_INVOKABLE bool activateApp(const QString &appId);
    // Brings the app's most recently used window forward, on any workspace
    // (labwc switches to it) and minimized or not. False when it has none.
    Q_INVOKABLE bool focusApp(const QString &appId);

    // Show Desktop: minimizes every window on this workspace; a second call
    // brings back the ones it minimized. Focusing or opening a window, or
    // switching workspaces, ends it.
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
    int m_workspace = -1;

    void update();
    void assignFocusedToCurrent();
    bool onCurrent(int workspace) const { return workspace < 0 || m_workspace < 0 || workspace == m_workspace; }
    void setDesktopShown(bool shown);
};
