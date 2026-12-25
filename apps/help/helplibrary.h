#pragma once

#include <QColor>
#include <QQuickTextDocument>
#include <QUrl>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// The help pages: Markdown files under share/freesbee/help/<language>/, the
// first folder with an index.md winning, in the user's language when there
// is a translation (pt_BR, then pt, then en). Pages are named by their path
// in that folder ("index.md", "topics/updates.md"); an app's page is named
// after the app ("calculator.md"), and other apps may install their own.
//
// Pages are local files only. They render without HTML and without remote
// images, so a page can neither run anything nor reach the network.
class HelpLibrary : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Help)
    QML_SINGLETON

    // The topics for the sidebar, from index.md: [{ title, pages: [{ title, page }] }].
    Q_PROPERTY(QVariantList sections READ sections CONSTANT)
    // The page to open first (from the command line).
    Q_PROPERTY(QString startPage READ startPage CONSTANT)
    Q_PROPERTY(bool found READ found CONSTANT)

public:
    explicit HelpLibrary(QObject *parent = nullptr);
    // For tests: a folder holding <language>/index.md, and a language.
    HelpLibrary(const QStringList &roots, const QString &language, QObject *parent = nullptr);

    QVariantList sections() const { return m_sections; }
    QString startPage() const { return m_startPage; }
    bool found() const { return !m_folder.isEmpty(); }
    QString folder() const { return m_folder; }

    // From the command line: "", a page, or an app id ("calculator",
    // "freesbee-calculator"); an unknown one opens the home page.
    void setStart(const QString &argument);
    Q_INVOKABLE QString pageFor(const QString &argument) const;

    // The page's title: its first "# " heading, or the file name.
    Q_INVOKABLE QString title(const QString &page) const;
    // Puts the page into a TextEdit's document (textDocument), links and code
    // blocks and tables in the theme's colors; false when there is no such page.
    Q_INVOKABLE bool show(QQuickTextDocument *target, const QString &page, const QColor &link,
                          const QColor &codeBackground, const QColor &border) const;
    // The file URL relative images and links resolve against.
    Q_INVOKABLE QUrl baseUrl(const QString &page) const;

    // What a clicked link means: { kind: "page", page } inside Help,
    // { kind: "external", url } for the browser, or { kind: "none" }.
    Q_INVOKABLE QVariantMap resolveLink(const QString &fromPage, const QString &link) const;
    // Opens an http(s) or mailto link in the user's apps; false when nothing
    // could (no browser installed).
    Q_INVOKABLE bool openExternal(const QString &url) const;
    Q_INVOKABLE void copy(const QString &text) const;

    // Pages matching every word of the query, title matches first:
    // [{ page, title, snippet }].
    Q_INVOKABLE QVariantList search(const QString &query) const;

    // Markdown as shown: raw HTML left out, remote images turned into their
    // alt text. Public for the tests.
    static QString sanitize(const QString &markdown);

private:
    void load(const QStringList &folders);
    QString path(const QString &page) const;   // "" if not a page of ours
    QString read(const QString &page) const;
    QStringList pages() const;

    QString m_folder;            // .../help/<language>
    QStringList m_extraFolders;  // the same language in other data dirs (other apps' pages)
    QVariantList m_sections;
    QString m_startPage = QStringLiteral("index.md");
};
