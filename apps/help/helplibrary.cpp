#include "helplibrary.h"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QQuickTextDocument>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextDocumentFragment>
#include <QTextFrame>
#include <QTextTable>
#include <QUrl>

namespace {

// The user's language, then the fallbacks: pt_BR, pt, en.
QStringList languagesFor(const QString &locale)
{
    QStringList languages;
    if (!locale.isEmpty() && locale != QLatin1String("C"))
        languages << locale;
    const QString base = locale.section(QLatin1Char('_'), 0, 0);
    if (!base.isEmpty() && base != locale && base != QLatin1String("C"))
        languages << base;
    if (!languages.contains(QLatin1String("en")))
        languages << QStringLiteral("en");
    return languages;
}

bool isLocalScheme(const QString &scheme)
{
    return scheme.isEmpty() || scheme == QLatin1String("file") || scheme == QLatin1String("qrc");
}

QString plainText(const QString &markdown)
{
    QTextDocument doc;
    doc.setMarkdown(markdown, QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub | QTextDocument::MarkdownNoHTML));
    return doc.toPlainText();
}

// Every existing <root>/<language>, languages first.
QStringList foldersFor(const QStringList &roots, const QStringList &languages)
{
    QStringList folders;
    for (const QString &language : languages) {
        for (const QString &root : roots) {
            const QString dir = QDir::cleanPath(root + QLatin1Char('/') + language);
            if (QFileInfo(dir).isDir() && !folders.contains(dir))
                folders << dir;
        }
    }
    return folders;
}

} // namespace

HelpLibrary::HelpLibrary(QObject *parent)
    : QObject(parent)
{
    QStringList roots;
    for (const QString &dir : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation))
        roots << dir + QStringLiteral("/freesbee/help");
    roots << QCoreApplication::applicationDirPath() + QStringLiteral("/../share/freesbee/help");
    // Last, for a run from the build tree: the sources (docs/user/<language>).
#ifdef FREESBEE_HELP_SOURCE_ROOT
    roots << QStringLiteral(FREESBEE_HELP_SOURCE_ROOT);
#endif
    QStringList folders = foldersFor(roots, languagesFor(QLocale::system().name()));
    // Pages being written (FREESBEE_HELP_DIR=docs/user/en) come first.
    if (const QString own = qEnvironmentVariable("FREESBEE_HELP_DIR"); !own.isEmpty())
        folders.prepend(QDir::cleanPath(own));
    load(folders);
}

HelpLibrary::HelpLibrary(const QStringList &roots, const QString &language, QObject *parent)
    : QObject(parent)
{
    load(foldersFor(roots, languagesFor(language)));
}

void HelpLibrary::load(const QStringList &folders)
{
    // The first folder with an index.md is home; the others still give pages
    // (other apps', and English ones not translated yet).
    for (const QString &dir : folders) {
        if (QFileInfo::exists(dir + QStringLiteral("/index.md"))) {
            m_folder = dir;
            break;
        }
    }
    m_extraFolders = folders;
    m_extraFolders.removeAll(m_folder);

    // The sidebar: "## Section" headings and "- [Title](page.md)" items.
    m_sections.clear();
    QSet<QString> listed{QStringLiteral("index.md")};
    QVariantMap section{{QStringLiteral("title"), QString()}};
    QVariantList entries;
    auto flush = [&] {
        if (!entries.isEmpty()) {
            section.insert(QStringLiteral("pages"), entries);
            m_sections << section;
        }
        entries.clear();
    };
    static const QRegularExpression item(QStringLiteral(R"(^\s*[-*]\s+\[([^\]]+)\]\(([^)\s]+)\))"));
    const QStringList lines = read(QStringLiteral("index.md")).split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.startsWith(QLatin1String("## "))) {
            flush();
            section = {{QStringLiteral("title"), line.mid(3).trimmed()}};
            continue;
        }
        const QRegularExpressionMatch match = item.match(line);
        if (!match.hasMatch())
            continue;
        const QVariantMap link = resolveLink(QStringLiteral("index.md"), match.captured(2));
        if (link.value(QStringLiteral("kind")) != QLatin1String("page"))
            continue;
        const QString page = link.value(QStringLiteral("page")).toString();
        listed << page;
        entries << QVariantMap{{QStringLiteral("title"), match.captured(1)}, {QStringLiteral("page"), page}};
    }
    flush();

    // Pages other apps installed, not on the home page.
    QVariantList more;
    QStringList others;
    for (const QString &page : pages()) {
        if (!page.contains(QLatin1Char('/')) && !listed.contains(page) && !others.contains(page))
            others << page;
    }
    for (const QString &page : std::as_const(others))
        more << QVariantMap{{QStringLiteral("title"), title(page)}, {QStringLiteral("page"), page}};
    if (!more.isEmpty())
        m_sections << QVariantMap{{QStringLiteral("title"), tr("More Apps")}, {QStringLiteral("pages"), more}};
}

QStringList HelpLibrary::pages() const
{
    QStringList all;
    QStringList folders = m_extraFolders;
    if (!m_folder.isEmpty())
        folders.prepend(m_folder);
    for (const QString &folder : std::as_const(folders)) {
        const QDir dir(folder);
        // Two levels: pages and topics/pages.
        for (const QString &name : dir.entryList({QStringLiteral("*.md")}, QDir::Files, QDir::Name))
            if (!all.contains(name))
                all << name;
        for (const QString &sub : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            for (const QString &name : QDir(dir.filePath(sub)).entryList({QStringLiteral("*.md")}, QDir::Files, QDir::Name)) {
                const QString page = sub + QLatin1Char('/') + name;
                if (!all.contains(page))
                    all << page;
            }
        }
    }
    return all;
}

QString HelpLibrary::path(const QString &page) const
{
    static const QRegularExpression safe(QStringLiteral("^[A-Za-z0-9_-][A-Za-z0-9._/-]*\\.md$"));
    const QString clean = QDir::cleanPath(page);
    if (!safe.match(clean).hasMatch() || clean.startsWith(QLatin1String("..")) || clean.contains(QLatin1String("/..")))
        return {};
    QStringList folders = m_extraFolders;
    if (!m_folder.isEmpty())
        folders.prepend(m_folder);
    for (const QString &folder : std::as_const(folders)) {
        const QString file = folder + QLatin1Char('/') + clean;
        if (QFileInfo(file).isFile())
            return file;
    }
    return {};
}

QString HelpLibrary::read(const QString &page) const
{
    QFile file(path(page));
    if (file.fileName().isEmpty() || !file.open(QIODevice::ReadOnly))
        return {};
    // Help pages are small; a huge file is not one.
    return QString::fromUtf8(file.read(1 << 20));
}

void HelpLibrary::setStart(const QString &argument)
{
    m_startPage = pageFor(argument);
}

QString HelpLibrary::pageFor(const QString &argument) const
{
    QString name = argument.trimmed();
    if (name.isEmpty())
        return QStringLiteral("index.md");
    if (!name.endsWith(QLatin1String(".md"))) {
        if (name.endsWith(QLatin1String(".desktop")))
            name.chop(8);
        // An app id: freesbee-calculator is calculator.md, foot is foot.md.
        for (const QString &candidate : {name, name.startsWith(QLatin1String("freesbee-")) ? name.mid(9) : QString()}) {
            if (!candidate.isEmpty() && !path(candidate + QStringLiteral(".md")).isEmpty())
                return candidate + QStringLiteral(".md");
        }
        return QStringLiteral("index.md");
    }
    return path(name).isEmpty() ? QStringLiteral("index.md") : QDir::cleanPath(name);
}

QString HelpLibrary::title(const QString &page) const
{
    const QStringList lines = read(page).split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        if (line.startsWith(QLatin1String("# ")))
            return line.mid(2).trimmed();
    }
    return QFileInfo(page).completeBaseName();
}

QString HelpLibrary::sanitize(const QString &markdown)
{
    // ![alt](http://…) and reference images to remote addresses: the alt text.
    static const QRegularExpression remoteImage(
        QStringLiteral(R"(!\[([^\]]*)\]\(\s*<?[A-Za-z][A-Za-z0-9+.-]*:[^)]*\))"));
    QString out = markdown;
    QRegularExpressionMatchIterator it = remoteImage.globalMatch(markdown);
    QList<QRegularExpressionMatch> found;
    while (it.hasNext())
        found << it.next();
    for (auto m = found.crbegin(); m != found.crend(); ++m) {
        const QString target = m->captured(0);
        if (target.contains(QLatin1String("](file:")) || target.contains(QLatin1String("](qrc:")))
            continue;
        out.replace(m->capturedStart(), m->capturedLength(), m->captured(1));
    }
    return out;
}

bool HelpLibrary::show(QQuickTextDocument *target, const QString &page, const QColor &link,
                       const QColor &codeBackground, const QColor &border) const
{
    if (!target || !target->textDocument())
        return false;
    const QString markdown = read(page);
    QTextDocument doc;
    doc.setMarkdown(sanitize(markdown), QTextDocument::MarkdownFeatures(QTextDocument::MarkdownDialectGitHub | QTextDocument::MarkdownNoHTML));

    // Links in the theme's color, code blocks shaded, room around headings, images
    // only from local files. The changes are collected first: changing a
    // format while walking the fragments would split them under the walk.
    struct Change { int start, end; QTextCharFormat format; };
    QList<Change> changes;
    QList<QPair<QTextBlock, QTextBlockFormat>> blocks;
    QList<QPair<int, int>> fences;   // runs of code block lines: start, end
    for (QTextBlock block = doc.begin(); block.isValid(); block = block.next()) {
        QTextBlockFormat blockFormat = block.blockFormat();
        const bool fence = blockFormat.hasProperty(QTextFormat::BlockCodeFence);
        if (fence) {
            if (fences.isEmpty() || fences.last().second != block.position() - 1)
                fences << qMakePair(block.position(), block.position() + block.length() - 1);
            else
                fences.last().second = block.position() + block.length() - 1;
        } else if (blockFormat.headingLevel() > 0) {
            blockFormat.setTopMargin(blockFormat.headingLevel() == 1 ? 4 : 18);
            blockFormat.setBottomMargin(6);
            blocks << qMakePair(block, blockFormat);
        }
        for (auto it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment part = it.fragment();
            QTextCharFormat format = part.charFormat();
            bool changed = false;
            if (format.isImageFormat()) {
                QTextImageFormat image = format.toImageFormat();
                if (!isLocalScheme(QUrl(image.name()).scheme())) {
                    image.setName(QString());
                    format = image;
                    changed = true;
                }
            }
            if (format.isAnchor()) {
                format.setForeground(link);
                format.setFontUnderline(false);
                changed = true;
            }
            // Inline code keeps only its font: TextEdit draws a shade
            // under it a character off.
            if (changed)
                changes << Change{part.position(), part.position() + part.length(), format};
        }
    }
    for (const auto &[block, format] : std::as_const(blocks))
        QTextCursor(block).setBlockFormat(format);
    for (const Change &change : std::as_const(changes)) {
        QTextCursor range(&doc);
        range.setPosition(change.start);
        range.setPosition(change.end, QTextCursor::KeepAnchor);
        range.setCharFormat(change.format);
    }
    // Code blocks in a shaded frame (TextEdit paints frames, not block
    // backgrounds); from the last, so the earlier positions hold.
    QTextFrameFormat frame;
    frame.setBackground(codeBackground);
    frame.setPadding(8);
    frame.setTopMargin(0);
    frame.setBottomMargin(8);
    frame.setBorder(0);
    // Tables: thin lines in the theme's border color, full width.
    const QList<QTextFrame *> frames = doc.rootFrame()->childFrames();
    for (QTextFrame *child : frames) {
        if (auto *table = qobject_cast<QTextTable *>(child)) {
            QTextTableFormat format = table->format();
            format.setBorder(1);
            format.setBorderBrush(border);
            format.setBorderCollapse(true);
            format.setCellSpacing(0);
            format.setCellPadding(6);
            format.setWidth(QTextLength(QTextLength::PercentageLength, 100));
            format.setTopMargin(4);
            format.setBottomMargin(8);
            table->setFormat(format);
        }
    }
    for (auto run = fences.crbegin(); run != fences.crend(); ++run) {
        QTextCursor range(&doc);
        range.setPosition(run->first);
        range.setPosition(run->second, QTextCursor::KeepAnchor);
        range.insertFrame(frame);
    }

    QTextDocument *shown = target->textDocument();
    shown->clear();
    QTextCursor(shown).insertFragment(QTextDocumentFragment(&doc));
    return !markdown.isEmpty();
}

QUrl HelpLibrary::baseUrl(const QString &page) const
{
    const QString file = path(page);
    return file.isEmpty() ? QUrl() : QUrl::fromLocalFile(file);
}

QVariantMap HelpLibrary::resolveLink(const QString &fromPage, const QString &link) const
{
    const QUrl url(link.trimmed());
    const QString scheme = url.scheme().toLower();
    if (scheme == QLatin1String("http") || scheme == QLatin1String("https") || scheme == QLatin1String("mailto"))
        return {{QStringLiteral("kind"), QStringLiteral("external")}, {QStringLiteral("url"), url.toString()}};
    if (!scheme.isEmpty() || url.path().isEmpty() || url.path().startsWith(QLatin1Char('/')))
        return {{QStringLiteral("kind"), QStringLiteral("none")}};
    const QString dir = QFileInfo(fromPage).path();
    const QString page = QDir::cleanPath(dir == QLatin1String(".") ? url.path() : dir + QLatin1Char('/') + url.path());
    if (path(page).isEmpty())
        return {{QStringLiteral("kind"), QStringLiteral("none")}};
    return {{QStringLiteral("kind"), QStringLiteral("page")}, {QStringLiteral("page"), page}};
}

bool HelpLibrary::openExternal(const QString &url) const
{
    const QUrl target(url);
    const QString scheme = target.scheme().toLower();
    if (scheme != QLatin1String("http") && scheme != QLatin1String("https") && scheme != QLatin1String("mailto"))
        return false;
    return QDesktopServices::openUrl(target);
}

void HelpLibrary::copy(const QString &text) const
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}

QVariantList HelpLibrary::search(const QString &query) const
{
    const QStringList words = query.simplified().toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts);
    if (words.isEmpty())
        return {};
    QVariantList inTitle, inText;
    for (const QString &page : pages()) {
        // The home page only lists the others.
        if (page == QLatin1String("index.md"))
            continue;
        const QString name = title(page);
        QString text = plainText(read(page)).trimmed();
        if (text.startsWith(name))
            text = text.mid(name.size());
        const QString all = (name + QLatin1Char('\n') + text).toLower();
        if (!std::all_of(words.cbegin(), words.cend(), [&all](const QString &w) { return all.contains(w); }))
            continue;
        // A bit of text around the first word, on one line.
        const QString flat = text.simplified();
        const qsizetype at = flat.toLower().indexOf(words.first());
        QString snippet = at < 0 ? flat.left(110) : flat.mid(qMax<qsizetype>(0, at - 40), 110);
        if (at > 40)
            snippet.prepend(QChar(0x2026));
        if (snippet.size() >= 110)
            snippet.append(QChar(0x2026));
        const QVariantMap hit{{QStringLiteral("page"), page}, {QStringLiteral("title"), name},
                              {QStringLiteral("snippet"), snippet}};
        const QString lowerName = name.toLower();
        if (std::any_of(words.cbegin(), words.cend(), [&lowerName](const QString &w) { return lowerName.contains(w); }))
            inTitle << hit;
        else
            inText << hit;
    }
    return inTitle + inText;
}
