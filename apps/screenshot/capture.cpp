#include "capture.h"

#include <QElapsedTimer>
#include <QHash>
#include <QSocketNotifier>
#include <QTransform>

#include <wayland-client.h>

#include "ext-data-control-v1-client-protocol.h"
#include "ext-foreign-toplevel-list-v1-client-protocol.h"
#include "ext-image-capture-source-v1-client-protocol.h"
#include "ext-image-copy-capture-v1-client-protocol.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <functional>
#include <poll.h>
#include <sys/mman.h>
#include <unistd.h>

namespace {

// Each answer the compositor owes us comes within this time, or the step
// fails instead of hanging (a compositor that stopped answering).
constexpr int timeoutMs = 5000;

struct Output
{
    wl_output *output = nullptr;
    uint32_t global = 0;
    QString name;
};

struct Toplevel
{
    ext_foreign_toplevel_handle_v1 *handle = nullptr;
    QString id;
    QString title;
    QString appId;
    bool closed = false;
};

// What a capture session and its frame report.
struct Session
{
    int width = 0;
    int height = 0;
    QList<uint32_t> formats;
    bool done = false;
    bool stopped = false;
    // Frame
    uint32_t transform = WL_OUTPUT_TRANSFORM_NORMAL;
    bool ready = false;
    bool failed = false;
};

// Shared memory for one frame.
struct Buffer
{
    int fd = -1;
    void *data = MAP_FAILED;
    size_t size = 0;
    wl_shm_pool *pool = nullptr;
    wl_buffer *buffer = nullptr;

    ~Buffer()
    {
        if (buffer)
            wl_buffer_destroy(buffer);
        if (pool)
            wl_shm_pool_destroy(pool);
        if (data != MAP_FAILED)
            munmap(data, size);
        if (fd >= 0)
            close(fd);
    }
};

int anonymousFile(size_t size)
{
#if defined(__FreeBSD__)
    const int fd = shm_open(SHM_ANON, O_RDWR | O_CLOEXEC, 0600);
#else
    const int fd = memfd_create("freesbee-screenshot", MFD_CLOEXEC);
#endif
    if (fd < 0)
        return -1;
    if (ftruncate(fd, off_t(size)) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

// The QImage format that reads a wl_shm format as it lies in memory (both
// are little-endian 32-bit words), or Invalid.
QImage::Format imageFormat(uint32_t format)
{
    switch (format) {
    case WL_SHM_FORMAT_XRGB8888: return QImage::Format_RGB32;
    case WL_SHM_FORMAT_ARGB8888: return QImage::Format_ARGB32;
    case WL_SHM_FORMAT_XBGR8888: return QImage::Format_RGBX8888;
    case WL_SHM_FORMAT_ABGR8888: return QImage::Format_RGBA8888;
    default: return QImage::Format_Invalid;
    }
}

// The buffer holds the picture as the output shows it on its panel: the
// logical picture turned (counter-clockwise) and maybe flipped by `transform`.
// Undo that: turn back clockwise, then flip.
QImage upright(const QImage &image, uint32_t transform)
{
    int degrees = 0;
    switch (transform) {
    case WL_OUTPUT_TRANSFORM_90: case WL_OUTPUT_TRANSFORM_FLIPPED_90: degrees = 90; break;
    case WL_OUTPUT_TRANSFORM_180: case WL_OUTPUT_TRANSFORM_FLIPPED_180: degrees = 180; break;
    case WL_OUTPUT_TRANSFORM_270: case WL_OUTPUT_TRANSFORM_FLIPPED_270: degrees = 270; break;
    default: break;
    }
    QImage out = degrees ? image.transformed(QTransform().rotate(degrees)) : image;
    if (transform >= WL_OUTPUT_TRANSFORM_FLIPPED)
        out = out.flipped(Qt::Horizontal);
    return out;
}

} // namespace

struct Capture::Private
{
    Capture *q = nullptr;
    wl_display *display = nullptr;
    wl_registry *registry = nullptr;
    wl_shm *shm = nullptr;
    wl_seat *seat = nullptr;
    QList<Output *> outputs;
    ext_image_copy_capture_manager_v1 *copyManager = nullptr;
    ext_output_image_capture_source_manager_v1 *outputSources = nullptr;
    ext_foreign_toplevel_image_capture_source_manager_v1 *toplevelSources = nullptr;
    ext_foreign_toplevel_list_v1 *toplevelList = nullptr;
    QList<Toplevel *> toplevels;
    ext_data_control_manager_v1 *dataManager = nullptr;
    ext_data_control_device_v1 *dataDevice = nullptr;
    ext_data_control_source_v1 *dataSource = nullptr;
    QList<ext_data_control_offer_v1 *> offers;
    QByteArray clipboard;
    QSocketNotifier *notifier = nullptr;
    QString error;

    // Reads and handles events until done() or the time runs out.
    bool dispatchUntil(const std::function<bool()> &done)
    {
        QElapsedTimer timer;
        timer.start();
        while (!done()) {
            while (wl_display_prepare_read(display) != 0)
                wl_display_dispatch_pending(display);
            if (done()) {
                wl_display_cancel_read(display);
                break;
            }
            wl_display_flush(display);
            const qint64 left = timeoutMs - timer.elapsed();
            if (left <= 0) {
                wl_display_cancel_read(display);
                return false;
            }
            pollfd fd{wl_display_get_fd(display), POLLIN, 0};
            const int ready = poll(&fd, 1, int(left));
            if (ready <= 0) {
                wl_display_cancel_read(display);
                if (ready < 0 && errno == EINTR)
                    continue;
                return false;
            }
            if (wl_display_read_events(display) < 0)
                return false;
            wl_display_dispatch_pending(display);
        }
        return wl_display_get_error(display) == 0;
    }

    bool roundtrip()
    {
        return display && wl_display_roundtrip(display) >= 0;
    }

    // One frame from a source, as an upright image.
    QImage captureSource(ext_image_capture_source_v1 *source, bool pointer);
};

// ---------------------------------------------------------------- Listeners

namespace {

void outputGeometry(void *, wl_output *, int32_t, int32_t, int32_t, int32_t, int32_t,
                    const char *, const char *, int32_t) {}
void outputMode(void *, wl_output *, uint32_t, int32_t, int32_t, int32_t) {}
void outputDone(void *, wl_output *) {}
void outputScale(void *, wl_output *, int32_t) {}
void outputName(void *data, wl_output *, const char *name)
{
    static_cast<Output *>(data)->name = QString::fromUtf8(name);
}
void outputDescription(void *, wl_output *, const char *) {}

const wl_output_listener outputListener{outputGeometry, outputMode, outputDone, outputScale,
                                        outputName, outputDescription};

void toplevelClosed(void *data, ext_foreign_toplevel_handle_v1 *)
{
    static_cast<Toplevel *>(data)->closed = true;
}
void toplevelDone(void *, ext_foreign_toplevel_handle_v1 *) {}
void toplevelTitle(void *data, ext_foreign_toplevel_handle_v1 *, const char *title)
{
    static_cast<Toplevel *>(data)->title = QString::fromUtf8(title);
}
void toplevelAppId(void *data, ext_foreign_toplevel_handle_v1 *, const char *appId)
{
    static_cast<Toplevel *>(data)->appId = QString::fromUtf8(appId);
}
void toplevelIdentifier(void *data, ext_foreign_toplevel_handle_v1 *, const char *id)
{
    static_cast<Toplevel *>(data)->id = QString::fromUtf8(id);
}

const ext_foreign_toplevel_handle_v1_listener toplevelListener{
    toplevelClosed, toplevelDone, toplevelTitle, toplevelAppId, toplevelIdentifier};

void listToplevel(void *data, ext_foreign_toplevel_list_v1 *, ext_foreign_toplevel_handle_v1 *handle)
{
    auto *d = static_cast<Capture::Private *>(data);
    auto *toplevel = new Toplevel;
    toplevel->handle = handle;
    ext_foreign_toplevel_handle_v1_add_listener(handle, &toplevelListener, toplevel);
    d->toplevels << toplevel;
}
void listFinished(void *, ext_foreign_toplevel_list_v1 *) {}

const ext_foreign_toplevel_list_v1_listener toplevelListListener{listToplevel, listFinished};

void sessionBufferSize(void *data, ext_image_copy_capture_session_v1 *, uint32_t width, uint32_t height)
{
    auto *s = static_cast<Session *>(data);
    s->width = int(width);
    s->height = int(height);
}
void sessionShmFormat(void *data, ext_image_copy_capture_session_v1 *, uint32_t format)
{
    static_cast<Session *>(data)->formats << format;
}
void sessionDmabufDevice(void *, ext_image_copy_capture_session_v1 *, wl_array *) {}
void sessionDmabufFormat(void *, ext_image_copy_capture_session_v1 *, uint32_t, wl_array *) {}
void sessionDone(void *data, ext_image_copy_capture_session_v1 *)
{
    static_cast<Session *>(data)->done = true;
}
void sessionStopped(void *data, ext_image_copy_capture_session_v1 *)
{
    static_cast<Session *>(data)->stopped = true;
}

const ext_image_copy_capture_session_v1_listener sessionListener{
    sessionBufferSize, sessionShmFormat, sessionDmabufDevice, sessionDmabufFormat,
    sessionDone, sessionStopped};

void frameTransform(void *data, ext_image_copy_capture_frame_v1 *, uint32_t transform)
{
    static_cast<Session *>(data)->transform = transform;
}
void frameDamage(void *, ext_image_copy_capture_frame_v1 *, int32_t, int32_t, int32_t, int32_t) {}
void framePresentationTime(void *, ext_image_copy_capture_frame_v1 *, uint32_t, uint32_t, uint32_t) {}
void frameReady(void *data, ext_image_copy_capture_frame_v1 *)
{
    static_cast<Session *>(data)->ready = true;
}
void frameFailed(void *data, ext_image_copy_capture_frame_v1 *, uint32_t)
{
    static_cast<Session *>(data)->failed = true;
}

const ext_image_copy_capture_frame_v1_listener frameListener{
    frameTransform, frameDamage, framePresentationTime, frameReady, frameFailed};

// The clipboard: ignore what others offer (we only set it), serve ours.
void offerMime(void *, ext_data_control_offer_v1 *, const char *) {}
const ext_data_control_offer_v1_listener offerListener{offerMime};

void deviceDataOffer(void *data, ext_data_control_device_v1 *, ext_data_control_offer_v1 *offer)
{
    ext_data_control_offer_v1_add_listener(offer, &offerListener, nullptr);
    static_cast<Capture::Private *>(data)->offers << offer;
}
// A new selection makes the offers before it useless.
void dropOffers(Capture::Private *d, ext_data_control_offer_v1 *keep)
{
    for (auto *offer : std::as_const(d->offers)) {
        if (offer != keep)
            ext_data_control_offer_v1_destroy(offer);
    }
    d->offers.clear();
    if (keep)
        d->offers << keep;
}
void deviceSelection(void *data, ext_data_control_device_v1 *, ext_data_control_offer_v1 *offer)
{
    dropOffers(static_cast<Capture::Private *>(data), offer);
}
void deviceFinished(void *data, ext_data_control_device_v1 *device)
{
    auto *d = static_cast<Capture::Private *>(data);
    ext_data_control_device_v1_destroy(device);
    d->dataDevice = nullptr;
}
void devicePrimarySelection(void *, ext_data_control_device_v1 *, ext_data_control_offer_v1 *) {}

const ext_data_control_device_v1_listener deviceListener{
    deviceDataOffer, deviceSelection, deviceFinished, devicePrimarySelection};

void sourceSend(void *data, ext_data_control_source_v1 *, const char *, int32_t fd)
{
    const QByteArray &png = static_cast<Capture::Private *>(data)->clipboard;
    // The pasting program reads at its pace: write it all, waiting as needed.
    const int flags = fcntl(fd, F_GETFL);
    if (flags >= 0)
        fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);
    qsizetype written = 0;
    while (written < png.size()) {
        const ssize_t n = write(fd, png.constData() + written, size_t(png.size() - written));
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        written += n;
    }
    close(fd);
}
void sourceCancelled(void *data, ext_data_control_source_v1 *source)
{
    auto *d = static_cast<Capture::Private *>(data);
    ext_data_control_source_v1_destroy(source);
    if (d->dataSource == source) {
        d->dataSource = nullptr;
        d->clipboard.clear();
        emit d->q->copyEnded();
    }
}

const ext_data_control_source_v1_listener sourceListener{sourceSend, sourceCancelled};

void seatCapabilities(void *, wl_seat *, uint32_t) {}
void seatName(void *, wl_seat *, const char *) {}
const wl_seat_listener seatListener{seatCapabilities, seatName};

void registryGlobal(void *data, wl_registry *registry, uint32_t name, const char *interface, uint32_t version)
{
    auto *d = static_cast<Capture::Private *>(data);
    const auto is = [interface](const wl_interface &i) { return std::strcmp(interface, i.name) == 0; };
    if (is(wl_shm_interface)) {
        d->shm = static_cast<wl_shm *>(wl_registry_bind(registry, name, &wl_shm_interface, 1));
    } else if (is(wl_output_interface) && version >= 4) {
        // Version 4 tells the output's name, to match it with Qt's screens.
        auto *output = new Output;
        output->global = name;
        output->output = static_cast<wl_output *>(wl_registry_bind(registry, name, &wl_output_interface, 4));
        wl_output_add_listener(output->output, &outputListener, output);
        d->outputs << output;
    } else if (is(wl_seat_interface) && !d->seat) {
        d->seat = static_cast<wl_seat *>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
        wl_seat_add_listener(d->seat, &seatListener, nullptr);
    } else if (is(ext_image_copy_capture_manager_v1_interface)) {
        d->copyManager = static_cast<ext_image_copy_capture_manager_v1 *>(
            wl_registry_bind(registry, name, &ext_image_copy_capture_manager_v1_interface, 1));
    } else if (is(ext_output_image_capture_source_manager_v1_interface)) {
        d->outputSources = static_cast<ext_output_image_capture_source_manager_v1 *>(
            wl_registry_bind(registry, name, &ext_output_image_capture_source_manager_v1_interface, 1));
    } else if (is(ext_foreign_toplevel_image_capture_source_manager_v1_interface)) {
        d->toplevelSources = static_cast<ext_foreign_toplevel_image_capture_source_manager_v1 *>(
            wl_registry_bind(registry, name, &ext_foreign_toplevel_image_capture_source_manager_v1_interface, 1));
    } else if (is(ext_foreign_toplevel_list_v1_interface)) {
        d->toplevelList = static_cast<ext_foreign_toplevel_list_v1 *>(
            wl_registry_bind(registry, name, &ext_foreign_toplevel_list_v1_interface, 1));
        ext_foreign_toplevel_list_v1_add_listener(d->toplevelList, &toplevelListListener, d);
    } else if (is(ext_data_control_manager_v1_interface)) {
        d->dataManager = static_cast<ext_data_control_manager_v1 *>(
            wl_registry_bind(registry, name, &ext_data_control_manager_v1_interface, 1));
    }
}

void registryGlobalRemove(void *data, wl_registry *, uint32_t name)
{
    auto *d = static_cast<Capture::Private *>(data);
    for (qsizetype i = 0; i < d->outputs.size(); ++i) {
        if (d->outputs.at(i)->global == name) {
            Output *output = d->outputs.takeAt(i);
            wl_output_release(output->output);
            delete output;
            return;
        }
    }
}

const wl_registry_listener registryListener{registryGlobal, registryGlobalRemove};

} // namespace

// ---------------------------------------------------------------- Capture

QImage Capture::Private::captureSource(ext_image_capture_source_v1 *source, bool pointer)
{
    Session s;
    auto *session = ext_image_copy_capture_manager_v1_create_session(
        copyManager, source,
        pointer ? EXT_IMAGE_COPY_CAPTURE_MANAGER_V1_OPTIONS_PAINT_CURSORS : 0);
    ext_image_copy_capture_session_v1_add_listener(session, &sessionListener, &s);
    const auto endSession = [&] {
        ext_image_copy_capture_session_v1_destroy(session);
        ext_image_capture_source_v1_destroy(source);
        wl_display_flush(display);
    };

    if (!dispatchUntil([&] { return s.done || s.stopped; }) || s.stopped || s.width <= 0 || s.height <= 0) {
        endSession();
        return {};
    }
    // (WL_SHM_FORMAT_ARGB8888 is 0, so a separate flag says one was found.)
    uint32_t format = 0;
    bool found = false;
    for (uint32_t f : {WL_SHM_FORMAT_XRGB8888, WL_SHM_FORMAT_ARGB8888,
                       WL_SHM_FORMAT_XBGR8888, WL_SHM_FORMAT_ABGR8888}) {
        if (s.formats.contains(f)) {
            format = f;
            found = true;
            break;
        }
    }
    if (!found) {
        error = QStringLiteral("no shared memory format this program reads");
        endSession();
        return {};
    }

    Buffer buffer;
    const int stride = s.width * 4;
    buffer.size = size_t(stride) * size_t(s.height);
    buffer.fd = anonymousFile(buffer.size);
    if (buffer.fd >= 0)
        buffer.data = mmap(nullptr, buffer.size, PROT_READ | PROT_WRITE, MAP_SHARED, buffer.fd, 0);
    if (buffer.data == MAP_FAILED) {
        error = QStringLiteral("cannot make shared memory: %1").arg(QString::fromLocal8Bit(std::strerror(errno)));
        endSession();
        return {};
    }
    buffer.pool = wl_shm_create_pool(shm, buffer.fd, int32_t(buffer.size));
    buffer.buffer = wl_shm_pool_create_buffer(buffer.pool, 0, s.width, s.height, stride, format);

    auto *frame = ext_image_copy_capture_session_v1_create_frame(session);
    ext_image_copy_capture_frame_v1_add_listener(frame, &frameListener, &s);
    ext_image_copy_capture_frame_v1_attach_buffer(frame, buffer.buffer);
    ext_image_copy_capture_frame_v1_damage_buffer(frame, 0, 0, s.width, s.height);
    ext_image_copy_capture_frame_v1_capture(frame);

    const bool finished = dispatchUntil([&] { return s.ready || s.failed || s.stopped; });
    QImage image;
    if (finished && s.ready) {
        const QImage view(static_cast<const uchar *>(buffer.data), s.width, s.height, stride,
                          imageFormat(format));
        // Copied out of the shared memory, which goes away below. ARGB keeps
        // a window's transparent corners.
        image = upright(view.convertToFormat(QImage::Format_ARGB32), s.transform);
    }
    ext_image_copy_capture_frame_v1_destroy(frame);
    endSession();
    return image;
}

Capture::Capture(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
    d->q = this;
    d->display = wl_display_connect(nullptr);
    if (!d->display) {
        d->error = tr("Not running in a Wayland session.");
        return;
    }
    d->registry = wl_display_get_registry(d->display);
    wl_registry_add_listener(d->registry, &registryListener, d.get());
    // Globals, then their first events (output names, the window list).
    d->roundtrip();
    d->roundtrip();
    if (!d->copyManager || !d->outputSources || !d->shm)
        d->error = tr("This compositor cannot take screenshots (it lacks ext-image-copy-capture-v1).");

    // Clipboard requests arrive while Qt's event loop runs.
    d->notifier = new QSocketNotifier(wl_display_get_fd(d->display), QSocketNotifier::Read, this);
    connect(d->notifier, &QSocketNotifier::activated, this, [this] {
        if (wl_display_prepare_read(d->display) == 0)
            wl_display_read_events(d->display);
        wl_display_dispatch_pending(d->display);
        wl_display_flush(d->display);
    });
}

Capture::~Capture()
{
    if (!d->display)
        return;
    delete d->notifier;
    d->notifier = nullptr;
    for (Toplevel *t : std::as_const(d->toplevels)) {
        ext_foreign_toplevel_handle_v1_destroy(t->handle);
        delete t;
    }
    for (Output *o : std::as_const(d->outputs)) {
        wl_output_release(o->output);
        delete o;
    }
    dropOffers(d.get(), nullptr);
    if (d->dataSource)
        ext_data_control_source_v1_destroy(d->dataSource);
    if (d->dataDevice)
        ext_data_control_device_v1_destroy(d->dataDevice);
    if (d->dataManager)
        ext_data_control_manager_v1_destroy(d->dataManager);
    if (d->toplevelList)
        ext_foreign_toplevel_list_v1_destroy(d->toplevelList);
    if (d->toplevelSources)
        ext_foreign_toplevel_image_capture_source_manager_v1_destroy(d->toplevelSources);
    if (d->outputSources)
        ext_output_image_capture_source_manager_v1_destroy(d->outputSources);
    if (d->copyManager)
        ext_image_copy_capture_manager_v1_destroy(d->copyManager);
    if (d->seat)
        wl_seat_destroy(d->seat);
    if (d->shm)
        wl_shm_destroy(d->shm);
    wl_registry_destroy(d->registry);
    wl_display_disconnect(d->display);
}

bool Capture::available() const
{
    return d->copyManager && d->outputSources && d->shm;
}

bool Capture::canCaptureWindows() const
{
    return available() && d->toplevelSources && d->toplevelList;
}

bool Capture::canCopy() const
{
    return d->dataManager && d->seat;
}

QString Capture::error() const
{
    return d->error;
}

QList<Capture::Screen> Capture::captureScreens(bool pointer)
{
    QList<Screen> screens;
    if (!available())
        return screens;
    for (const Output *output : std::as_const(d->outputs)) {
        auto *source = ext_output_image_capture_source_manager_v1_create_source(d->outputSources, output->output);
        const QImage image = d->captureSource(source, pointer);
        if (!image.isNull())
            screens << Screen{output->name, image};
    }
    if (screens.isEmpty() && d->error.isEmpty())
        d->error = tr("The compositor did not send a picture of the screen.");
    return screens;
}

QList<Capture::Window> Capture::windows()
{
    QList<Window> list;
    if (!canCaptureWindows())
        return list;
    d->roundtrip();   // titles changed or windows opened since
    for (const Toplevel *t : std::as_const(d->toplevels)) {
        if (!t->closed && !t->id.isEmpty())
            list << Window{t->id, t->title, t->appId};
    }
    return list;
}

QImage Capture::captureWindow(const QString &id)
{
    if (!canCaptureWindows())
        return {};
    for (const Toplevel *t : std::as_const(d->toplevels)) {
        if (t->id == id && !t->closed) {
            auto *source = ext_foreign_toplevel_image_capture_source_manager_v1_create_source(
                d->toplevelSources, t->handle);
            return d->captureSource(source, false);
        }
    }
    return {};
}

bool Capture::copy(const QByteArray &png)
{
    if (!canCopy() || png.isEmpty())
        return false;
    if (!d->dataDevice) {
        d->dataDevice = ext_data_control_manager_v1_get_data_device(d->dataManager, d->seat);
        ext_data_control_device_v1_add_listener(d->dataDevice, &deviceListener, d.get());
    }
    if (d->dataSource)
        ext_data_control_source_v1_destroy(d->dataSource);
    d->clipboard = png;
    d->dataSource = ext_data_control_manager_v1_create_data_source(d->dataManager);
    ext_data_control_source_v1_add_listener(d->dataSource, &sourceListener, d.get());
    ext_data_control_source_v1_offer(d->dataSource, "image/png");
    ext_data_control_device_v1_set_selection(d->dataDevice, d->dataSource);
    return d->roundtrip();
}
