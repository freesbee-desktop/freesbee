#include "textfiles.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSaveFile>
#include <QStringConverter>
#include <QUrl>

namespace {

constexpr qint64 maxSize = 64 * 1024 * 1024;

} // namespace

TextFiles::TextFiles(QObject *parent)
    : QObject(parent)
{
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        // Saving by rename (as editors do) replaces the file: watch the new one.
        if (QFileInfo::exists(path) && !m_watcher.files().contains(path))
            m_watcher.addPath(path);
        emit changedOnDisk(path);
    });
}

QString TextFiles::homePath() const
{
    return QDir::homePath();
}

QStringList TextFiles::startFiles() const
{
    QStringList out;
    const QStringList args = QCoreApplication::arguments();
    for (qsizetype i = 1; i < args.size(); ++i) {
        const QString &arg = args.at(i);
        if (arg.startsWith(u'-'))
            continue;
        const QUrl url(arg);
        const QString path = url.isLocalFile() ? url.toLocalFile() : arg;
        const QFileInfo info(QDir::current().absoluteFilePath(path));
        if (info.isDir())
            continue;
        out << QDir::cleanPath(info.absoluteFilePath());
    }
    return out;
}

QVariantMap TextFiles::read(const QString &path) const
{
    QVariantMap result{
        {QStringLiteral("ok"), false},
        {QStringLiteral("text"), QString()},
        {QStringLiteral("encoding"), QStringLiteral("UTF-8")},
        {QStringLiteral("lineEnding"), QStringLiteral("LF")},
        {QStringLiteral("bom"), false},
        {QStringLiteral("readOnly"), false},
        {QStringLiteral("mtime"), qint64(-1)},
        {QStringLiteral("error"), QString()},
    };
    const QFileInfo info(path);
    if (!info.exists()) {
        // A new file: it is made on the first save, if the folder allows.
        result[QStringLiteral("ok")] = true;
        result[QStringLiteral("readOnly")] = !QFileInfo(info.absolutePath()).isWritable();
        return result;
    }
    if (info.isDir()) {
        result[QStringLiteral("error")] = tr("“%1” is a folder.").arg(info.fileName());
        return result;
    }
    if (info.size() > maxSize) {
        result[QStringLiteral("error")] = tr("“%1” is too large to open (%2 MB).")
                                              .arg(info.fileName()).arg(info.size() / (1024 * 1024));
        return result;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        result[QStringLiteral("error")] = tr("“%1” could not be opened: %2").arg(info.fileName(), file.errorString());
        return result;
    }
    QByteArray bytes = file.readAll();
    if (bytes.left(8192).contains('\0')) {
        result[QStringLiteral("error")] = tr("“%1” is not a text file.").arg(info.fileName());
        return result;
    }
    bool bom = false;
    if (bytes.startsWith("\xEF\xBB\xBF")) {
        bom = true;
        bytes.remove(0, 3);
    }
    QStringDecoder utf8(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    QString text = utf8.decode(bytes);
    QString encoding = QStringLiteral("UTF-8");
    if (utf8.hasError()) {
        // Not UTF-8: read it byte for byte, which never fails, and write it
        // back the same way.
        text = QString::fromLatin1(bytes);
        encoding = QStringLiteral("ISO-8859-1");
    }
    const bool crlf = text.contains(QLatin1String("\r\n"));
    if (crlf)
        text.replace(QLatin1String("\r\n"), QLatin1String("\n"));

    result[QStringLiteral("ok")] = true;
    result[QStringLiteral("text")] = text;
    result[QStringLiteral("encoding")] = encoding;
    result[QStringLiteral("lineEnding")] = crlf ? QStringLiteral("CRLF") : QStringLiteral("LF");
    result[QStringLiteral("bom")] = bom;
    result[QStringLiteral("readOnly")] = !info.isWritable();
    result[QStringLiteral("mtime")] = info.lastModified().toMSecsSinceEpoch();
    return result;
}

QString TextFiles::write(const QString &path, const QString &text, const QString &encoding,
                         const QString &lineEnding, bool bom) const
{
    QString out = text;
    if (lineEnding == QLatin1String("CRLF"))
        out.replace(QLatin1String("\n"), QLatin1String("\r\n"));
    QByteArray bytes;
    if (encoding == QLatin1String("ISO-8859-1")) {
        // Characters ISO-8859-1 cannot hold would be lost: save as UTF-8 then.
        bool fits = true;
        for (const QChar c : std::as_const(out)) {
            if (c.unicode() > 0xFF) {
                fits = false;
                break;
            }
        }
        bytes = fits ? out.toLatin1() : out.toUtf8();
    } else {
        if (bom)
            bytes = "\xEF\xBB\xBF";
        bytes += out.toUtf8();
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return tr("“%1” could not be saved: %2").arg(QFileInfo(path).fileName(), file.errorString());
    if (file.write(bytes) != bytes.size() || !file.commit())
        return tr("“%1” could not be saved: %2").arg(QFileInfo(path).fileName(), file.errorString());
    return {};
}

qint64 TextFiles::mtime(const QString &path) const
{
    const QFileInfo info(path);
    return info.exists() ? info.lastModified().toMSecsSinceEpoch() : -1;
}

bool TextFiles::exists(const QString &path) const
{
    return QFileInfo::exists(path);
}

QString TextFiles::fileName(const QString &path) const
{
    return QFileInfo(path).fileName();
}

QString TextFiles::folderOf(const QString &path) const
{
    return QFileInfo(path).absolutePath();
}

QString TextFiles::displayPath(const QString &path) const
{
    const QString home = QDir::homePath();
    if (path == home)
        return QStringLiteral("~");
    if (path.startsWith(home + u'/'))
        return u'~' + path.mid(home.size());
    return path;
}

QString TextFiles::language(const QString &path) const
{
    const QFileInfo info(path);
    const QString name = info.fileName().toLower();
    const QString ext = info.suffix().toLower();
    if (name == QLatin1String("makefile") || name == QLatin1String("gnumakefile") || ext == QLatin1String("mk"))
        return QStringLiteral("Makefile");
    if (name == QLatin1String("cmakelists.txt") || ext == QLatin1String("cmake"))
        return QStringLiteral("CMake");
    if (name.endsWith(QLatin1String("rc")) && name.startsWith(u'.'))
        return QStringLiteral("Shell");
    if (name == QLatin1String("rc.conf") || name == QLatin1String("loader.conf") || name == QLatin1String("sysctl.conf"))
        return QStringLiteral("Shell");
    static const QHash<QString, QString> byExt = {
        {QStringLiteral("md"), QStringLiteral("Markdown")}, {QStringLiteral("markdown"), QStringLiteral("Markdown")},
        {QStringLiteral("sh"), QStringLiteral("Shell")}, {QStringLiteral("csh"), QStringLiteral("Shell")},
        {QStringLiteral("zsh"), QStringLiteral("Shell")}, {QStringLiteral("bash"), QStringLiteral("Shell")},
        {QStringLiteral("c"), QStringLiteral("C")}, {QStringLiteral("h"), QStringLiteral("C")},
        {QStringLiteral("cpp"), QStringLiteral("C++")}, {QStringLiteral("cc"), QStringLiteral("C++")},
        {QStringLiteral("cxx"), QStringLiteral("C++")}, {QStringLiteral("hpp"), QStringLiteral("C++")},
        {QStringLiteral("py"), QStringLiteral("Python")}, {QStringLiteral("rs"), QStringLiteral("Rust")},
        {QStringLiteral("go"), QStringLiteral("Go")}, {QStringLiteral("js"), QStringLiteral("JavaScript")},
        {QStringLiteral("ts"), QStringLiteral("TypeScript")}, {QStringLiteral("qml"), QStringLiteral("QML")},
        {QStringLiteral("json"), QStringLiteral("JSON")}, {QStringLiteral("yaml"), QStringLiteral("YAML")},
        {QStringLiteral("yml"), QStringLiteral("YAML")}, {QStringLiteral("toml"), QStringLiteral("TOML")},
        {QStringLiteral("ini"), QStringLiteral("INI")}, {QStringLiteral("conf"), QStringLiteral("Config")},
        {QStringLiteral("xml"), QStringLiteral("XML")}, {QStringLiteral("html"), QStringLiteral("HTML")},
        {QStringLiteral("htm"), QStringLiteral("HTML")}, {QStringLiteral("css"), QStringLiteral("CSS")},
        {QStringLiteral("lua"), QStringLiteral("Lua")}, {QStringLiteral("rb"), QStringLiteral("Ruby")},
        {QStringLiteral("java"), QStringLiteral("Java")}, {QStringLiteral("sql"), QStringLiteral("SQL")},
        {QStringLiteral("diff"), QStringLiteral("Diff")}, {QStringLiteral("patch"), QStringLiteral("Diff")},
        {QStringLiteral("csv"), QStringLiteral("CSV")}, {QStringLiteral("desktop"), QStringLiteral("Desktop Entry")},
    };
    return byExt.value(ext, tr("Plain Text"));
}

static const QList<QPair<QString, QString>> &highlighted()
{
    static const QList<QPair<QString, QString>> list = {
        {QStringLiteral("C"), QStringLiteral("c")}, {QStringLiteral("C++"), QStringLiteral("cpp")},
        {QStringLiteral("CSS"), QStringLiteral("css")}, {QStringLiteral("Go"), QStringLiteral("go")},
        {QStringLiteral("HTML"), QStringLiteral("html")}, {QStringLiteral("Java"), QStringLiteral("java")},
        {QStringLiteral("JavaScript"), QStringLiteral("js")}, {QStringLiteral("JSON"), QStringLiteral("json")},
        {QStringLiteral("Python"), QStringLiteral("python")}, {QStringLiteral("QML"), QStringLiteral("qml")},
        {QStringLiteral("Rust"), QStringLiteral("rust")}, {QStringLiteral("Shell"), QStringLiteral("bash")},
        {QStringLiteral("SQL"), QStringLiteral("sql")}, {QStringLiteral("TypeScript"), QStringLiteral("ts")},
        {QStringLiteral("XML"), QStringLiteral("xml")}, {QStringLiteral("YAML"), QStringLiteral("yaml")},
    };
    return list;
}

QStringList TextFiles::syntaxes()
{
    QStringList out{tr("Plain Text")};
    for (const auto &entry : highlighted())
        out << entry.first;
    return out;
}

QString TextFiles::highlighterKey(const QString &language)
{
    for (const auto &entry : highlighted()) {
        if (entry.first == language)
            return entry.second;
    }
    return {};
}

void TextFiles::watch(const QStringList &paths)
{
    QStringList want;
    for (const QString &path : paths) {
        if (!path.isEmpty() && QFileInfo::exists(path))
            want << path;
    }
    const QStringList have = m_watcher.files();
    for (const QString &path : have) {
        if (!want.contains(path))
            m_watcher.removePath(path);
    }
    for (const QString &path : std::as_const(want)) {
        if (!have.contains(path))
            m_watcher.addPath(path);
    }
}
