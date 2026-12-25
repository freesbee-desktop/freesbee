#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqml.h>

// SyntaxHighlighter in the text editor's own QML module, so the editor does
// not import Mahina (or MahinaExtras) itself. With MahinaExtras it is
// Mahina's highlighter; without, a stand-in with the same properties that
// colors nothing.

#if defined(FREESBEE_HAVE_HIGHLIGHTER)

#include <syntaxhighlighter.h>

struct SyntaxHighlighterForeign
{
    Q_GADGET
    QML_FOREIGN(SyntaxHighlighter)
    QML_NAMED_ELEMENT(SyntaxHighlighter)
};

#else

class SyntaxHighlighter : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QObject *document MEMBER m_document NOTIFY changed)
    Q_PROPERTY(QString language MEMBER m_language NOTIFY changed)
    Q_PROPERTY(bool darkMode MEMBER m_darkMode NOTIFY changed)

public:
    using QObject::QObject;

signals:
    void changed();

private:
    QObject *m_document = nullptr;
    QString m_language;
    bool m_darkMode = false;
};

#endif
