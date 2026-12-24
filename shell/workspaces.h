#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <memory>

// labwc's workspaces (ext-workspace-v1): their names, which one is current,
// and switching between them. Follows changes made elsewhere too (Super+1..4,
// the window menu).
//
// Outside a compositor that offers the protocol, `available` is false and
// the bottom bar keeps its own four tiles.
class Workspaces : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    // Names in the compositor's order (labwc: rc.xml <desktops>).
    Q_PROPERTY(QStringList names READ names NOTIFY changed)
    Q_PROPERTY(int current READ current NOTIFY changed)

public:
    explicit Workspaces(QObject *parent = nullptr);
    ~Workspaces() override;

    bool available() const;
    QStringList names() const;
    int current() const;

    Q_INVOKABLE void activate(int index);

signals:
    void availableChanged();
    void changed();

private:
    struct Private;
    std::unique_ptr<Private> d;
};
