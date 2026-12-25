#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Default apps: which installed app opens web links, mail, folders, text,
// pictures, video, music and PDFs, and which terminal freesbee uses.
//
// The defaults are read the way xdg-open finds them (mimeapps.list in the
// config and data directories, freesbee's own freesbee-mimeapps.list
// included) and written to ~/.config/mimeapps.list, [Default Applications],
// one line per file type; the rest of that file is kept. The terminal is
// freesbee's own setting (FreesbeeSettings.terminal).
class DefaultApps : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // One map per row: id, label, apps (id, name, iconSource), current (an
    // app id, or "" when none), automatic (true when no default is set and
    // `current` is the app xdg-open would likely pick), custom (terminal
    // only: a command no installed terminal matches).
    Q_PROPERTY(QVariantList categories READ categories NOTIFY changed)

public:
    explicit DefaultApps(QObject *parent = nullptr);

    QVariantList categories() const { return m_categories; }

    // Rereads the installed apps and the defaults.
    Q_INVOKABLE void refresh();
    // Makes the app the default for the row (category id); false when the
    // file could not be written.
    Q_INVOKABLE bool setDefault(const QString &category, const QString &appId);

    // For tests: the user's file.
    static QString userFile();

Q_SIGNALS:
    void changed();

private:
    QVariantList m_categories;
};
