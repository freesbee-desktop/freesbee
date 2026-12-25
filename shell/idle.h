#pragma once

#include <QObject>

#include <memory>

class System;

// What happens when nobody uses the computer, as Settings → Energy sets it
// (settings.ini, group power; keys and defaults in common/power): the screens turn off after some minutes,
// locked first by default, and later the computer suspends. Separate times
// on battery and plugged in; 0 is never.
//
// The compositor tells when the user has been away (ext-idle-notify-v1,
// which honors idle inhibitors: a playing video keeps the screens on) and
// turns the screens off and on (wlr-output-power-management-unstable-v1).
// Without them (another compositor, no Qt Wayland client) nothing happens.
class Idle : public QObject
{
    Q_OBJECT

public:
    explicit Idle(System *system, QObject *parent = nullptr);
    ~Idle() override;

private:
    void apply();
    void displaysIdle();
    void suspendIdle();
    void active();

    System *m_system;
    struct Private;
    std::unique_ptr<Private> d;
};
