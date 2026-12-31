#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusMessage>
#endif

// What is playing, for quick settings: the media players on the session bus
// (MPRIS, org.mpris.MediaPlayer2.*: Firefox and Chromium for web players,
// VLC, mpv with its MPRIS script, Media), and their play, pause, next and
// previous.
//
// One player is current: the one playing that started last; with none
// playing, the one that played last. With several, next() in quick settings'
// header steps through them, until another starts playing.
//
// Cover art is shown only from a local file (file:): a player's URL is never
// fetched, as nothing in the shell loads from the network.
class MediaPlayers : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(int count READ count NOTIFY changed)
    // The current player: its name ("VLC media player"), its .desktop file's
    // name ("vlc", for the app icon), what it plays, and what it can do.
    Q_PROPERTY(QString identity READ identity NOTIFY changed)
    Q_PROPERTY(QString desktopEntry READ desktopEntry NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString artist READ artist NOTIFY changed)
    Q_PROPERTY(QUrl artUrl READ artUrl NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    Q_PROPERTY(bool canPlayPause READ canPlayPause NOTIFY changed)
    Q_PROPERTY(bool canNext READ canNext NOTIFY changed)
    Q_PROPERTY(bool canPrevious READ canPrevious NOTIFY changed)
    Q_PROPERTY(bool canRaise READ canRaise NOTIFY changed)

public:
    explicit MediaPlayers(QObject *parent = nullptr);

    // Follows the players on the session bus.
    void start();

    int count() const { return int(m_players.size()); }
    QString identity() const { return current() ? current()->identity : QString(); }
    QString desktopEntry() const { return current() ? current()->desktopEntry : QString(); }
    QString title() const { return current() ? current()->title : QString(); }
    QString artist() const { return current() ? current()->artist : QString(); }
    QUrl artUrl() const { return current() ? current()->artUrl : QUrl(); }
    bool playing() const { return current() && current()->status == QLatin1String("Playing"); }
    bool canPlayPause() const { return current() && (current()->canPlay || current()->canPause); }
    bool canNext() const { return current() && current()->canNext; }
    bool canPrevious() const { return current() && current()->canPrevious; }
    bool canRaise() const { return current() && current()->canRaise; }

    Q_INVOKABLE void playPause();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    // Brings the player's window forward.
    Q_INVOKABLE void raise();
    // The next player becomes current (several players).
    Q_INVOKABLE void switchPlayer();

signals:
    void changed();

#ifdef FREESBEE_HAVE_DBUS
private slots:
    void nameOwnerChanged(const QString &name, const QString &oldOwner, const QString &newOwner);
    void propertiesChanged(const QDBusMessage &message);
#endif

private:
    struct Player
    {
        QString service;   // org.mpris.MediaPlayer2.<name>
        QString owner;     // its unique name, which signals come from
        QString identity, desktopEntry;
        QString title, artist, status;
        QUrl artUrl;
        bool canPlay = false, canPause = false, canNext = false, canPrevious = false;
        bool canControl = true, canRaise = false;
        quint64 lastPlayed = 0;   // when it was last seen playing (a counter)
    };

    const Player *current() const;
    Player *find(const QString &service);
    void add(const QString &service, const QString &owner);
    void remove(const QString &service);
    void fetch(const QString &service);
    void call(const QString &interface, const QString &method);

    QList<Player> m_players;
    QString m_pinned;          // the player chosen with switchPlayer()
    quint64 m_clock = 0;
};
