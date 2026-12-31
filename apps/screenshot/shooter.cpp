#include "shooter.h"
#include "capture.h"

#include <freesbee/freesbeesettings.h>
#include <freesbee/sound.h>

#include <QBuffer>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLinearGradient>
#include <QPainter>
#include <QQuickWindow>
#include <QScreen>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#ifdef FREESBEE_HAVE_DBUS
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#endif

#ifdef FREESBEE_HAVE_LAYERSHELL
#include <LayerShellQt/Window>
#endif

namespace {

const QString saveToKey = QStringLiteral("screenshot/saveTo");
const QString delayKey = QStringLiteral("screenshot/delay");
const QString pointerKey = QStringLiteral("screenshot/pointer");

// The toolbar and the selection go away before the picture: give the
// compositor time to draw the screen without them.
constexpr int hideMs = 300;

// How long a copy that nobody takes over keeps being served, at most: then
// the program ends and the clipboard empties, as when any app quits.
constexpr int clipboardHours = 12;

// A demo screen: Freesbee's colors and a few window shapes.
QImage demoScreen(const QSize &size, int index)
{
    QImage image(size, QImage::Format_ARGB32);
    QPainter p(&image);
    QLinearGradient g(0, 0, size.width(), size.height());
    g.setColorAt(0, index % 2 ? QColor(0x14283D) : QColor(0xF5F5F2));
    g.setColorAt(1, index % 2 ? QColor(0x1D3B5C) : QColor(0xE1E8F0));
    p.fillRect(image.rect(), g);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0xFFFFFF));
    p.drawRoundedRect(QRectF(size.width() * 0.12, size.height() * 0.16, size.width() * 0.42, size.height() * 0.5), 12, 12);
    p.setBrush(QColor(0xF5B700));
    p.drawRoundedRect(QRectF(size.width() * 0.6, size.height() * 0.3, size.width() * 0.28, size.height() * 0.42), 12, 12);
    p.setBrush(QColor(0x14283D));
    p.drawRect(QRectF(0, 0, size.width(), 32));
    return image;
}

QImage demoWindow(const QSize &size, const QColor &accent)
{
    QImage image(size, QImage::Format_ARGB32);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QColor(0xE4E6EA));
    p.setBrush(Qt::white);
    p.drawRoundedRect(QRectF(image.rect()).adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);
    p.setPen(Qt::NoPen);
    p.setBrush(accent);
    p.drawRoundedRect(QRectF(24, 64, size.width() - 48, size.height() * 0.4), 8, 8);
    p.setBrush(QColor(0xF1F2F4));
    for (int i = 0; i < 3; ++i)
        p.drawRoundedRect(QRectF(24, size.height() * 0.55 + i * 28, size.width() * (0.8 - i * 0.2), 14), 4, 4);
    return image;
}

QString uniquePath(const QString &dir, const QString &base)
{
    QString path = QDir(dir).filePath(base + QStringLiteral(".png"));
    for (int n = 2; QFileInfo::exists(path); ++n)
        path = QDir(dir).filePath(QStringLiteral("%1 %2.png").arg(base).arg(n));
    return path;
}

} // namespace

Shooter *Shooter::instance()
{
    static auto *shooter = new Shooter(qApp);
    return shooter;
}

Shooter::Shooter(QObject *parent)
    : QObject(parent)
{
    connect(Freesbee::Settings::instance(), &Freesbee::Settings::changed, this, &Shooter::optionsChanged);
}

Capture *Shooter::capture()
{
    if (!m_capture && !m_demo) {
        m_capture = new Capture(this);
        connect(m_capture, &Capture::copyEnded, this, &Shooter::quit);
    }
    return m_capture;
}

void Shooter::setDemo(bool demo)
{
    m_demo = demo;
}

bool Shooter::available() const
{
    if (m_demo)
        return true;
    auto *self = const_cast<Shooter *>(this);
    const bool ok = self->capture()->available();
    if (!ok && m_error != m_capture->error()) {
        self->m_error = m_capture->error();
        emit self->errorChanged();
    }
    return ok;
}

bool Shooter::canCaptureWindows() const
{
    return m_demo || const_cast<Shooter *>(this)->capture()->canCaptureWindows();
}

QString Shooter::saveTo() const
{
    const QString where = Freesbee::Settings::instance()->value(saveToKey, QStringLiteral("screenshots")).toString();
    return where == QLatin1String("desktop") || where == QLatin1String("clipboard") ? where : QStringLiteral("screenshots");
}

void Shooter::setSaveTo(const QString &where)
{
    Freesbee::Settings::instance()->setValue(saveToKey, where, QStringLiteral("screenshots"));
}

int Shooter::delay() const
{
    const int seconds = Freesbee::Settings::instance()->value(delayKey, 0).toInt();
    return seconds == 5 || seconds == 10 ? seconds : 0;
}

void Shooter::setDelay(int seconds)
{
    Freesbee::Settings::instance()->setValue(delayKey, seconds, 0);
}

bool Shooter::pointer() const
{
    return Freesbee::Settings::instance()->value(pointerKey, false).toBool();
}

void Shooter::setPointer(bool shown)
{
    Freesbee::Settings::instance()->setValue(pointerKey, shown, false);
}

QString Shooter::screenshotsFolder() const
{
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    //: The folder in Pictures where screenshots are saved.
    return QDir(pictures.isEmpty() ? QDir::homePath() : pictures).filePath(tr("Screenshots"));
}

QString Shooter::screenshotsFolderShown() const
{
    const QString folder = screenshotsFolder();
    const QString home = QDir::homePath();
    return folder.startsWith(home + u'/') ? u'~' + folder.mid(home.size()) : folder;
}

QVariantList Shooter::windows() const
{
    QVariantList list;
    for (const Window &w : m_windows) {
        list << QVariantMap{{QStringLiteral("id"), w.id}, {QStringLiteral("title"), w.title},
                            {QStringLiteral("appId"), w.appId},
                            {QStringLiteral("width"), w.image.width()},
                            {QStringLiteral("height"), w.image.height()}};
    }
    return list;
}

QImage Shooter::frozen(const QString &screen) const
{
    if (m_frozen.size() == 1)
        return m_frozen.constBegin().value();
    return m_frozen.value(screen);
}

QImage Shooter::window(int index) const
{
    return index >= 0 && index < m_windows.size() ? m_windows.at(index).image : QImage();
}

void Shooter::fail(const QString &error)
{
    m_error = error;
    emit errorChanged();
    emit finished();
    // From a shortcut there is no window to say it in.
    if (!error.isEmpty() && m_file.isEmpty())
        notifyError(error);
    QTimer::singleShot(0, this, &Shooter::quit);
}

void Shooter::notifyError(const QString &error)
{
#ifdef FREESBEE_HAVE_DBUS
    if (m_demo)
        return;
    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
    call << tr("Screenshot") << uint(0) << QStringLiteral("freesbee-screenshot")
         << tr("Could not take the screenshot") << error << QStringList()
         << QVariantMap{{QStringLiteral("desktop-entry"), QStringLiteral("freesbee-screenshot")}} << int(-1);
    QDBusConnection::sessionBus().call(call, QDBus::Block, 2000);
#else
    Q_UNUSED(error);
#endif
}

void Shooter::after(bool timer, const std::function<void()> &step)
{
    const int ms = hideMs + (timer ? delay() * 1000 : 0);
    QTimer::singleShot(ms, this, step);
}

void Shooter::captureScreens(bool timer)
{
    after(timer, [this] {
        QList<QImage> images;
        if (m_demo) {
            const auto screens = QGuiApplication::screens();
            for (int i = 0; i < screens.size(); ++i)
                images << demoScreen(screens.at(i)->size() * screens.at(i)->devicePixelRatio(), i);
        } else {
            for (const Capture::Screen &s : capture()->captureScreens(pointer()))
                images << s.image;
        }
        if (images.isEmpty())
            return fail(m_demo ? QString() : capture()->error());
        deliver(images);
    });
}

bool Shooter::freeze()
{
    m_frozen.clear();
    if (m_demo) {
        const auto screens = QGuiApplication::screens();
        for (int i = 0; i < screens.size(); ++i)
            m_frozen.insert(screens.at(i)->name(), demoScreen(screens.at(i)->size() * screens.at(i)->devicePixelRatio(), i));
    } else {
        for (const Capture::Screen &s : capture()->captureScreens(pointer()))
            m_frozen.insert(s.name, s.image);
    }
    emit frozenChanged();
    if (m_frozen.isEmpty()) {
        m_error = m_demo ? QString() : capture()->error();
        emit errorChanged();
        return false;
    }
    return true;
}

void Shooter::captureRegion(const QString &screen, const QRectF &rect, const QSizeF &viewSize, bool timer)
{
    after(timer && delay() > 0, [this, screen, rect, viewSize, timer] {
        QImage image = frozen(screen);
        if (timer && delay() > 0 && !m_demo) {
            // A new picture, of what the screen shows after the wait.
            const QList<Capture::Screen> screens = capture()->captureScreens(pointer());
            for (const Capture::Screen &s : screens) {
                if (s.name == screen || screens.size() == 1)
                    image = s.image;
            }
        }
        if (image.isNull() || viewSize.isEmpty())
            return fail(m_demo ? QString() : capture()->error());
        const qreal sx = image.width() / viewSize.width();
        const qreal sy = image.height() / viewSize.height();
        const QRect area = QRectF(rect.x() * sx, rect.y() * sy, rect.width() * sx, rect.height() * sy)
                               .toAlignedRect().intersected(image.rect());
        if (area.isEmpty())
            return fail(QString());
        deliver({image.copy(area)});
    });
}

bool Shooter::loadWindows()
{
    m_windows.clear();
    if (m_demo) {
        m_windows << Window{QStringLiteral("1"), tr("Files"), QStringLiteral("freesbee-filemanager"),
                            demoWindow(QSize(920, 580), QColor(0x2F6FDE))}
                  << Window{QStringLiteral("2"), tr("notes.md — Text Editor"), QStringLiteral("freesbee-text-editor"),
                            demoWindow(QSize(1000, 680), QColor(0xF5B700))}
                  << Window{QStringLiteral("3"), tr("Calculator"), QStringLiteral("freesbee-calculator"),
                            demoWindow(QSize(340, 520), QColor(0x14283D))};
    } else {
        for (const Capture::Window &w : capture()->windows()) {
            const QImage image = capture()->captureWindow(w.id);
            if (!image.isNull())
                m_windows << Window{w.id, w.title, w.appId, image};
        }
    }
    emit windowsChanged();
    return !m_windows.isEmpty();
}

void Shooter::captureWindow(int index, bool timer)
{
    if (index < 0 || index >= m_windows.size())
        return fail(QString());
    const Window chosen = m_windows.at(index);
    if (!timer || delay() == 0 || m_demo) {
        deliver({chosen.image});
        return;
    }
    after(true, [this, chosen] {
        const QImage image = capture()->captureWindow(chosen.id);
        if (image.isNull())
            return fail(tr("The window closed before the picture."));
        deliver({image});
    });
}

void Shooter::deliver(const QList<QImage> &images)
{
    const QString where = m_file.isEmpty() ? saveTo() : QString();
    // Only the clipboard: only one picture fits there, the first screen's.
    const bool clipboardOnly = where == QLatin1String("clipboard") && !m_demo && capture()->canCopy();

    QStringList files;
    if (!m_file.isEmpty()) {
        for (int i = 0; i < images.size(); ++i) {
            QString path = m_file;
            if (i > 0) {
                const QFileInfo info(m_file);
                path = info.dir().filePath(QStringLiteral("%1-%2.%3").arg(info.completeBaseName()).arg(i + 1).arg(info.suffix()));
            }
            if (!images.at(i).save(path, "PNG"))
                return fail(tr("Could not save %1.").arg(path));
            files << path;
        }
        m_saved = files;
        // No notification here to carry it: the shell plays it.
        Freesbee::playSound(QStringLiteral("screen-capture"));
        emit finished();
        quit();
        return;
    }

    if (!clipboardOnly) {
        const QString dir = where == QLatin1String("desktop")
            ? QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)
            : screenshotsFolder();
        if (!QDir().mkpath(dir))
            return fail(tr("Could not make the folder %1.").arg(dir));
        const QDateTime now = QDateTime::currentDateTime();
        //: The file name of a screenshot: the date (2026-12-28) and the time (14.32.10).
        const QString base = tr("Screenshot %1 at %2")
                                 .arg(now.toString(QStringLiteral("yyyy-MM-dd")), now.toString(QStringLiteral("HH.mm.ss")));
        for (int i = 0; i < images.size(); ++i) {
            const QString name = images.size() > 1 ? QStringLiteral("%1 (%2)").arg(base).arg(i + 1) : base;
            const QString path = uniquePath(dir, name);
            if (!images.at(i).save(path, "PNG"))
                return fail(tr("Could not save %1.").arg(path));
            files << path;
        }
    }
    m_saved = files;

    bool copied = false;
    if (!m_demo && capture()->canCopy()) {
        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QIODevice::WriteOnly);
        images.first().save(&buffer, "PNG");
        copied = capture()->copy(png);
    }
    if (clipboardOnly && !copied)
        return fail(tr("Could not copy the screenshot."));

    notify(files, copied);
    emit finished();
    // Serve the clipboard until another copy takes it (copyEnded quits);
    // without one, stay a little for the notification's buttons.
    QTimer::singleShot(copied ? clipboardHours * 3600 * 1000 : 60 * 1000, this, &Shooter::quit);
}

void Shooter::notify(const QStringList &files, bool copied)
{
#ifdef FREESBEE_HAVE_DBUS
    if (m_demo)
        return;
    QString summary = files.isEmpty() ? tr("Screenshot copied") : tr("Screenshot saved");
    QString body;
    if (!files.isEmpty()) {
        body = files.size() > 1 ? tr("%n screenshots in %1", "", int(files.size())).arg(QFileInfo(files.first()).dir().dirName())
                                : QFileInfo(files.first()).fileName();
        if (copied)
            body += QLatin1Char('\n') + tr("Also on the clipboard.");
    } else {
        body = tr("Paste it into any app.");
    }
    QStringList actions;
    if (!files.isEmpty())
        actions << QStringLiteral("default") << tr("Open") << QStringLiteral("show") << tr("Show in Files");
    // The shutter, with the notification: one sound, and any notification
    // server plays at least its own.
    QVariantMap hints{{QStringLiteral("desktop-entry"), QStringLiteral("freesbee-screenshot")},
                      {QStringLiteral("sound-name"), QStringLiteral("screen-capture")}};
    if (!files.isEmpty())
        hints.insert(QStringLiteral("image-path"), QUrl::fromLocalFile(files.first()).toString());

    auto bus = QDBusConnection::sessionBus();
    QDBusMessage call = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("Notify"));
    call << tr("Screenshot") << uint(0) << QStringLiteral("freesbee-screenshot") << summary << body
         << actions << hints << int(-1);
    const QDBusReply<uint> reply = bus.call(call, QDBus::Block, 2000);
    if (!reply.isValid())
        return;
    m_notification = reply.value();
    bus.connect(QString(), QStringLiteral("/org/freedesktop/Notifications"),
                QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("ActionInvoked"),
                this, SLOT(onAction(uint,QString)));
#else
    Q_UNUSED(files);
    Q_UNUSED(copied);
#endif
}

void Shooter::onAction(uint id, const QString &action)
{
    if (id != m_notification || m_saved.isEmpty())
        return;
    if (action == QLatin1String("default"))
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_saved.first()));
    else if (action == QLatin1String("show"))
        QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(m_saved.first()).absolutePath()));
}

bool Shooter::layerShell() const
{
#ifdef FREESBEE_HAVE_LAYERSHELL
    return !m_demo && QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
#else
    return false;
#endif
}

void Shooter::pin(QQuickWindow *window, bool fill)
{
#ifdef FREESBEE_HAVE_LAYERSHELL
    if (!window || !layerShell())
        return;
    using Layer = LayerShellQt::Window;
    auto *surface = Layer::get(window);
    surface->setLayer(Layer::LayerOverlay);
    surface->setScope(QStringLiteral("freesbee-screenshot"));
    if (fill) {
        surface->setAnchors(Layer::Anchors(Layer::AnchorTop | Layer::AnchorBottom | Layer::AnchorLeft | Layer::AnchorRight));
        surface->setExclusiveZone(-1);
        surface->setKeyboardInteractivity(Layer::KeyboardInteractivityExclusive);
    } else {
        surface->setAnchors(Layer::Anchors(Layer::AnchorBottom));
        surface->setMargins(QMargins(0, 0, 0, 96));
        surface->setExclusiveZone(0);
        surface->setKeyboardInteractivity(Layer::KeyboardInteractivityOnDemand);
    }
#else
    Q_UNUSED(window);
    Q_UNUSED(fill);
#endif
}

void Shooter::quit()
{
    QCoreApplication::quit();
}

QImage ShotProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QImage image;
    const QString kind = id.section(QLatin1Char('/'), 0, 0);
    const QString key = QUrl::fromPercentEncoding(id.section(QLatin1Char('/'), 1).section(QLatin1Char('?'), 0, 0).toUtf8());
    if (kind == QLatin1String("screen"))
        image = Shooter::instance()->frozen(key);
    else if (kind == QLatin1String("window"))
        image = Shooter::instance()->window(key.toInt());
    if (size)
        *size = image.size();
    if (!image.isNull() && requestedSize.isValid() && !requestedSize.isEmpty())
        image = image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return image;
}
