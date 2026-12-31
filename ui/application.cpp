#include "freesbee/application.h"
#include "freesbee/probes.h"

#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QBuffer>
#include <QFile>
#include <QImage>
#include <QImageReader>
#include <QLibraryInfo>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>
#include <QTranslator>
#include <QUrl>

namespace Freesbee {

namespace {

// Whether an Image under item is still loading (asynchronous: true, as the
// wallpaper's 4K picture is). QQuickImageBase's status: 2 is Loading.
bool imageLoading(QQuickItem *item)
{
    if (item->inherits("QQuickImageBase") && item->property("status").toInt() == 2)
        return true;
    const QList<QQuickItem *> children = item->childItems();
    for (QQuickItem *child : children) {
        if (imageLoading(child))
            return true;
    }
    return false;
}

void saveScreenshots(const QString &dir)
{
    QDir().mkpath(dir);
    int n = 0;
    for (QWindow *window : QGuiApplication::topLevelWindows()) {
        auto *quickWindow = qobject_cast<QQuickWindow *>(window);
        if (!quickWindow || !quickWindow->isVisible())
            continue;
        QString name = quickWindow->title().toLower();
        name.replace(QRegularExpression(QStringLiteral("[^a-z0-9]+")), QStringLiteral("-"));
        const QString file = QDir(dir).filePath(QStringLiteral("%1-%2.png").arg(++n).arg(name));
        const bool saved = quickWindow->grabWindow().save(file);
        qInfo("freesbee: %s %s", saved ? "saved" : "could not save", qPrintable(file));
    }
    QCoreApplication::quit();
}

// After the delay, until no visible window has an image still loading (at
// most 10 s more), so a slow picture is not caught half there.
void saveWhenLoaded(const QString &dir, int waited)
{
    bool loading = false;
    for (QWindow *window : QGuiApplication::topLevelWindows()) {
        auto *quickWindow = qobject_cast<QQuickWindow *>(window);
        if (quickWindow && quickWindow->isVisible() && imageLoading(quickWindow->contentItem()))
            loading = true;
    }
    if (!loading || waited >= 10000) {
        if (loading)
            qWarning("freesbee: an image is still loading after 10 s; saving anyway");
        saveScreenshots(dir);
        return;
    }
    QTimer::singleShot(100, qGuiApp, [dir, waited] { saveWhenLoaded(dir, waited + 100); });
}

// FREESBEE_SCREENSHOT=<dir>: one second after start, once the images have
// loaded, save every visible window to <dir>/<n>-<title>.png and quit. For
// docs, CI and reviewing changes. Pair it with QT_QPA_PLATFORM=offscreen to
// render without a display. FREESBEE_SCREENSHOT_DELAY=<ms> waits longer, for
// pages that load data.
void scheduleScreenshots(const QString &dir)
{
    bool ok = false;
    const int delay = qEnvironmentVariableIntValue("FREESBEE_SCREENSHOT_DELAY", &ok);
    QTimer::singleShot(ok && delay > 0 ? delay : 1000, qGuiApp, [dir] { saveWhenLoaded(dir, 0); });
}

// image://freesbee-plate/<url>: a Freesbee app icon (an SVG, file: or qrc:,
// percent-encoded) with its navy plate lightened for dark mode. The plate is
// #1B3552 in the art, as the guidelines draw it; on the dark grid and bar
// that is 1.5:1, and the icons read as loose glyphs. #24456B is 1.9:1, and
// still navy. Anything else loads unchanged.
class PlateImageProvider : public QQuickImageProvider
{
public:
    PlateImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const QUrl url(QUrl::fromPercentEncoding(id.toUtf8()));
        const QString path = url.scheme() == QLatin1String("qrc")
            ? QLatin1Char(':') + url.path()
            : url.toLocalFile();
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            return {};
        QByteArray data = file.readAll();
        const bool svg = path.endsWith(QLatin1String(".svg"), Qt::CaseInsensitive);
        if (svg) {
            data.replace("#1B3552", "#24456B");
            data.replace("#1b3552", "#24456B");
        }
        QBuffer buffer(&data);
        buffer.open(QIODevice::ReadOnly);
        QImageReader reader(&buffer, svg ? QByteArray("svg") : QByteArray());
        if (size)
            *size = reader.size();
        if (requestedSize.width() > 0 && requestedSize.height() > 0)
            reader.setScaledSize(requestedSize);
        return reader.read();
    }
};

// Where the .qm files are looked for, first match winning:
// FREESBEE_TRANSLATIONS, the install (<bindir>/../share/freesbee/translations),
// the data directories, then the build tree.
QStringList translationDirs()
{
    QStringList dirs;
    if (const QString own = qEnvironmentVariable("FREESBEE_TRANSLATIONS"); !own.isEmpty())
        dirs << own;
    dirs << QCoreApplication::applicationDirPath() + QStringLiteral("/../share/freesbee/translations");
    for (const QString &data : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation))
        dirs << data + QStringLiteral("/freesbee/translations");
#ifdef FREESBEE_BUILD_TRANSLATIONS
    dirs << QStringLiteral(FREESBEE_BUILD_TRANSLATIONS);
#endif
    return dirs;
}

// Freesbee's strings in the user's language (LANG, LC_MESSAGES or LANGUAGE:
// QLocale's UI languages), plus Qt's own (standard buttons, dialogs). The
// first freesbee_<lang>.qm found wins. English needs none.
void loadTranslations()
{
    const QLocale locale;
    const QStringList dirs = translationDirs();
    auto *freesbee = new QTranslator(qGuiApp);
    for (const QString &dir : std::as_const(dirs)) {
        if (freesbee->load(locale, QStringLiteral("freesbee"), QStringLiteral("_"), dir)) {
            QCoreApplication::installTranslator(freesbee);
            break;
        }
    }
    auto *qt = new QTranslator(qGuiApp);
    if (qt->load(locale, QStringLiteral("qtbase"), QStringLiteral("_"), QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QCoreApplication::installTranslator(qt);
}

} // namespace

void prepareEngine(QQmlEngine &engine)
{
    static const bool once = [] {
        // Mahina's text fonts and the Phosphor icon fonts behind Icon { name: Icons.x }.
        const char *fonts[] = {
            "InterVariable", "JetBrainsMonoVariable",
            "Phosphor-Regular", "Phosphor-Thin", "Phosphor-Light",
            "Phosphor-Bold", "Phosphor-Fill", "Phosphor-Duotone",
        };
        for (const char *font : fonts)
            QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/Mahina/assets/fonts/%1.ttf").arg(QLatin1String(font)));

        loadTranslations();

        const QString dir = qEnvironmentVariable("FREESBEE_SCREENSHOT");
        if (!dir.isEmpty())
            scheduleScreenshots(dir);
        return true;
    }();
    Q_UNUSED(once);

    engine.addImportPath(QStringLiteral("qrc:/qt/qml"));
    // Freesbee's app icons on the lighter dark-mode plate (AppIcon).
    if (!engine.imageProvider(QStringLiteral("freesbee-plate")))
        engine.addImageProvider(QStringLiteral("freesbee-plate"), new PlateImageProvider);

    Probe::startup("engine");
    if (auto *appEngine = qobject_cast<QQmlApplicationEngine *>(&engine)) {
        QObject::connect(appEngine, &QQmlApplicationEngine::objectCreated, appEngine,
                         [](QObject *object, const QUrl &) {
            if (auto *window = qobject_cast<QQuickWindow *>(object)) {
                Probe::startup("window");
                Probe::watchFrames(window);
            }
        });
    }
}

QStringList translations()
{
    QStringList names;
    static const QRegularExpression file(QStringLiteral("^freesbee_([A-Za-z]+(?:_[A-Za-z]+)?)\\.qm$"));
    for (const QString &dir : translationDirs()) {
        for (const QString &entry : QDir(dir).entryList({QStringLiteral("freesbee_*.qm")}, QDir::Files)) {
            const QRegularExpressionMatch m = file.match(entry);
            if (m.hasMatch() && !names.contains(m.captured(1)))
                names << m.captured(1);
        }
    }
    names.sort();
    return names;
}

} // namespace Freesbee
