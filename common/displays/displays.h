#pragma once

#include <QObject>
#include <QVariantList>

#include <memory>

class QJSEngine;
class QQmlEngine;

namespace Freesbee {

// The screens, read and changed over wlr-output-management (labwc and other
// wlroots compositors): each output's modes, current mode, scale, rotation,
// position and whether it is on.
//
// Changes made in Settings are saved per set of connected screens, in
// ~/.config/freesbee/displays.json, and the shell applies the saved setup
// when the session starts and when a screen is plugged in or out (as kanshi
// does), so a laptop docked or not gets the right one.
//
// Outside a compositor with the protocol (the offscreen screenshots, GNOME),
// `available` is false and nothing changes.
class Displays : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool available READ available NOTIFY changed)
    // One map per output, in the compositor's order:
    //   name ("eDP-1"), id (make, model and serial, or the name: what saved
    //   setups are keyed by), title ("Built-in Display", or make and model),
    //   builtin, enabled, width, height, refresh (Hz), scale, x, y,
    //   transform (wl_output.transform: 0 normal, 1 90°, 2 180°, 3 270°…),
    //   physicalWidth, physicalHeight (mm), modes ([{ width, height,
    //   refresh, preferred }], largest first), preferredMode (index or -1),
    //   currentMode (index or -1).
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed)

public:
    explicit Displays(QObject *parent = nullptr);
    ~Displays() override;

    // For a QML singleton (QML_FOREIGN in the app that shows it).
    static Displays *create(QQmlEngine *, QJSEngine *);

    bool available() const;
    QVariantList outputs() const;

    // Asks the compositor for a setup: one map per output, keyed by name,
    // with enabled, width, height, refresh (a mode of the output; the
    // closest one is picked), scale, x, y, transform. Outputs left out keep
    // their state. With test, only checks it. The answer comes as finished().
    Q_INVOKABLE void apply(const QVariantList &setup, bool test = false);

    // The current setup in apply()'s format.
    Q_INVOKABLE QVariantList currentSetup() const;

    // Saves the current setup for the screens connected now.
    Q_INVOKABLE void save();
    // Applies the saved setup for the screens connected now, if there is one
    // and it differs from the current one. True when it asked for a change.
    Q_INVOKABLE bool restore();

    // The file saved setups go to.
    static QString file();

Q_SIGNALS:
    void changed();
    // The set of connected screens changed (also on the first report).
    void screensChanged();
    // Answer to apply(): ok, or the compositor refused or something changed
    // meanwhile (then try again).
    void finished(bool ok, bool test);

private:
    struct Private;
    std::unique_ptr<Private> d;
};

} // namespace Freesbee
