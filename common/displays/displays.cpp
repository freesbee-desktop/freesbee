#include "displays.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace Freesbee {

namespace {

QString keyFor(const QVariantList &outputs)
{
    QStringList ids;
    for (const QVariant &v : outputs)
        ids << v.toMap().value(QStringLiteral("id")).toString();
    ids.sort();
    return ids.join(u'|');
}

// Two setups the same, within rounding (refresh in Hz, scale).
bool sameSetup(const QVariantList &a, const QVariantList &b)
{
    if (a.size() != b.size())
        return false;
    for (const QVariant &va : a) {
        const QVariantMap ma = va.toMap();
        const auto it = std::find_if(b.begin(), b.end(), [&](const QVariant &vb) {
            return vb.toMap().value(QStringLiteral("name")) == ma.value(QStringLiteral("name"));
        });
        if (it == b.end())
            return false;
        const QVariantMap mb = it->toMap();
        const bool enabled = ma.value(QStringLiteral("enabled")).toBool();
        if (enabled != mb.value(QStringLiteral("enabled")).toBool())
            return false;
        if (!enabled)
            continue;
        for (const char *k : {"width", "height", "x", "y", "transform"}) {
            if (ma.value(QLatin1String(k)).toInt() != mb.value(QLatin1String(k)).toInt())
                return false;
        }
        if (std::abs(ma.value(QStringLiteral("refresh")).toDouble() - mb.value(QStringLiteral("refresh")).toDouble()) > 0.5)
            return false;
        if (std::abs(ma.value(QStringLiteral("scale")).toDouble() - mb.value(QStringLiteral("scale")).toDouble()) > 0.01)
            return false;
    }
    return true;
}

} // namespace

QString Displays::file()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
         + QStringLiteral("/freesbee/displays.json");
}

Displays *Displays::create(QQmlEngine *, QJSEngine *engine)
{
    auto *displays = new Displays;
    engine->setObjectOwnership(displays, QJSEngine::JavaScriptOwnership);
    return displays;
}

void Displays::save()
{
    const QVariantList outs = outputs();
    if (outs.isEmpty())
        return;
    QJsonObject root;
    {
        QFile in(file());
        if (in.open(QIODevice::ReadOnly))
            root = QJsonDocument::fromJson(in.readAll()).object();
    }
    QJsonObject setups = root.value(QStringLiteral("setups")).toObject();
    QJsonArray list;
    const QVariantList current = currentSetup();
    for (const QVariant &v : current) {
        QVariantMap m = v.toMap();
        // Saved by id (the screen), not by connector name, which can change
        // with the port it is plugged into.
        for (const QVariant &o : outs) {
            if (o.toMap().value(QStringLiteral("name")) == m.value(QStringLiteral("name")))
                m.insert(QStringLiteral("id"), o.toMap().value(QStringLiteral("id")));
        }
        list << QJsonObject::fromVariantMap(m);
    }
    setups.insert(keyFor(outs), list);
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("setups"), setups);

    QDir().mkpath(QFileInfo(file()).path());
    QSaveFile out(file());
    if (out.open(QIODevice::WriteOnly)) {
        out.write(QJsonDocument(root).toJson());
        out.commit();
    }
}

bool Displays::restore()
{
    const QVariantList outs = outputs();
    if (outs.isEmpty())
        return false;
    QFile in(file());
    if (!in.open(QIODevice::ReadOnly))
        return false;
    const QJsonArray saved = QJsonDocument::fromJson(in.readAll()).object()
                                 .value(QStringLiteral("setups")).toObject()
                                 .value(keyFor(outs)).toArray();
    if (saved.isEmpty())
        return false;
    // Map ids back to today's connector names.
    QVariantList setup;
    for (const QJsonValue &v : saved) {
        QVariantMap m = v.toObject().toVariantMap();
        const QString id = m.value(QStringLiteral("id")).toString();
        for (const QVariant &o : outs) {
            if (o.toMap().value(QStringLiteral("id")) == id)
                m.insert(QStringLiteral("name"), o.toMap().value(QStringLiteral("name")));
        }
        setup << m;
    }
    if (sameSetup(setup, currentSetup()))
        return false;
    apply(setup);
    return true;
}

} // namespace Freesbee

#ifdef FREESBEE_HAVE_WAYLAND
#include <QtWaylandClient/QWaylandClientExtensionTemplate>
#include <wayland-util.h>

#include "qwayland-wlr-output-management-unstable-v1.h"

namespace Freesbee {

namespace {

// A laptop's own panel, by the connector names drivers give it. Only the
// Wayland backend needs it, so it lives here.
bool isBuiltin(const QString &name)
{
    return name.startsWith(QLatin1String("eDP")) || name.startsWith(QLatin1String("LVDS"))
        || name.startsWith(QLatin1String("DSI"));
}

class Mode : public QtWayland::zwlr_output_mode_v1
{
public:
    explicit Mode(::zwlr_output_mode_v1 *mode) : zwlr_output_mode_v1(mode) {}
    ~Mode() override
    {
        if (zwlr_output_mode_v1_get_version(object()) >= 3)
            release();
        else
            zwlr_output_mode_v1_destroy(object());
    }

    int width = 0, height = 0, refresh = 0;  // refresh in mHz
    bool preferred = false;
    bool gone = false;

protected:
    void zwlr_output_mode_v1_size(int32_t w, int32_t h) override { width = w; height = h; }
    void zwlr_output_mode_v1_refresh(int32_t r) override { refresh = r; }
    void zwlr_output_mode_v1_preferred() override { preferred = true; }
    void zwlr_output_mode_v1_finished() override { gone = true; }
};

class Head : public QtWayland::zwlr_output_head_v1
{
public:
    explicit Head(::zwlr_output_head_v1 *head) : zwlr_output_head_v1(head) {}
    ~Head() override
    {
        if (zwlr_output_head_v1_get_version(object()) >= 3)
            release();
        else
            zwlr_output_head_v1_destroy(object());
    }

    QString name, description, make, model, serial;
    int physicalWidth = 0, physicalHeight = 0;
    bool enabled = false;
    ::zwlr_output_mode_v1 *current = nullptr;
    int x = 0, y = 0, transform = 0;
    double scale = 1.0;
    std::vector<std::unique_ptr<Mode>> modes;
    bool gone = false;

    Mode *modeFor(::zwlr_output_mode_v1 *m) const
    {
        for (const auto &mode : modes) {
            if (mode->object() == m)
                return mode.get();
        }
        return nullptr;
    }

protected:
    void zwlr_output_head_v1_name(const QString &v) override { name = v; }
    void zwlr_output_head_v1_description(const QString &v) override { description = v; }
    void zwlr_output_head_v1_physical_size(int32_t w, int32_t h) override { physicalWidth = w; physicalHeight = h; }
    void zwlr_output_head_v1_mode(::zwlr_output_mode_v1 *m) override { modes.push_back(std::make_unique<Mode>(m)); }
    void zwlr_output_head_v1_enabled(int32_t v) override { enabled = v != 0; }
    void zwlr_output_head_v1_current_mode(::zwlr_output_mode_v1 *m) override { current = m; }
    void zwlr_output_head_v1_position(int32_t px, int32_t py) override { x = px; y = py; }
    void zwlr_output_head_v1_transform(int32_t t) override { transform = t; }
    void zwlr_output_head_v1_scale(wl_fixed_t s) override { scale = wl_fixed_to_double(s); }
    void zwlr_output_head_v1_finished() override { gone = true; }
    void zwlr_output_head_v1_make(const QString &v) override { make = v; }
    void zwlr_output_head_v1_model(const QString &v) override { model = v; }
    void zwlr_output_head_v1_serial_number(const QString &v) override { serial = v; }
};

class ConfigHead : public QtWayland::zwlr_output_configuration_head_v1
{
public:
    explicit ConfigHead(::zwlr_output_configuration_head_v1 *h) : zwlr_output_configuration_head_v1(h) {}
    // Destroyed with its configuration (no destructor request).
    ~ConfigHead() override { zwlr_output_configuration_head_v1_destroy(object()); }
};

class Config : public QtWayland::zwlr_output_configuration_v1
{
public:
    explicit Config(::zwlr_output_configuration_v1 *c) : zwlr_output_configuration_v1(c) {}
    ~Config() override
    {
        heads.clear();
        destroy();
    }

    std::vector<std::unique_ptr<ConfigHead>> heads;
    std::function<void(bool)> onResult;

protected:
    void zwlr_output_configuration_v1_succeeded() override { if (onResult) onResult(true); }
    void zwlr_output_configuration_v1_failed() override { if (onResult) onResult(false); }
    void zwlr_output_configuration_v1_cancelled() override { if (onResult) onResult(false); }
};

class Manager : public QWaylandClientExtensionTemplate<Manager>, public QtWayland::zwlr_output_manager_v1
{
public:
    Manager() : QWaylandClientExtensionTemplate(4) {}
    using QWaylandClientExtension::initialize;
    ~Manager() override
    {
        if (isActive() && !finishedSent)
            stop();
    }

    std::function<void(::zwlr_output_head_v1 *)> onHead;
    std::function<void(uint32_t)> onDone;
    bool finishedSent = false;

protected:
    void zwlr_output_manager_v1_head(::zwlr_output_head_v1 *head) override { if (onHead) onHead(head); }
    void zwlr_output_manager_v1_done(uint32_t serial) override { if (onDone) onDone(serial); }
    void zwlr_output_manager_v1_finished() override { finishedSent = true; }
};

} // namespace

struct Displays::Private
{
    Manager manager;
    std::vector<std::unique_ptr<Head>> heads;
    uint32_t serial = 0;
    bool done = false;  // a first done arrived
    QVariantList outputs;
    std::vector<std::unique_ptr<Config>> pending;
};

Displays::Displays(QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
    d->manager.onHead = [this](::zwlr_output_head_v1 *h) { d->heads.push_back(std::make_unique<Head>(h)); };
    // Changes are atomic: take them all on done.
    d->manager.onDone = [this](uint32_t serial) {
        d->serial = serial;
        d->heads.erase(std::remove_if(d->heads.begin(), d->heads.end(), [](const auto &h) { return h->gone; }),
                       d->heads.end());
        for (const auto &h : d->heads) {
            h->modes.erase(std::remove_if(h->modes.begin(), h->modes.end(), [](const auto &m) { return m->gone; }),
                           h->modes.end());
        }

        QVariantList list;
        for (const auto &h : d->heads) {
            // Modes: largest first, then fastest; duplicates dropped.
            std::vector<Mode *> modes;
            for (const auto &m : h->modes)
                modes.push_back(m.get());
            std::stable_sort(modes.begin(), modes.end(), [](Mode *a, Mode *b) {
                if (a->width * a->height != b->width * b->height)
                    return a->width * a->height > b->width * b->height;
                return a->refresh > b->refresh;
            });
            QVariantList modeList;
            int preferred = -1, current = -1;
            Mode *cur = h->modeFor(h->current);
            for (Mode *m : modes) {
                if (m == cur)
                    current = int(modeList.size());
                if (m->preferred && preferred < 0)
                    preferred = int(modeList.size());
                modeList << QVariantMap{
                    {QStringLiteral("width"), m->width},
                    {QStringLiteral("height"), m->height},
                    {QStringLiteral("refresh"), m->refresh / 1000.0},
                    {QStringLiteral("preferred"), m->preferred},
                };
            }
            const bool builtin = isBuiltin(h->name);
            const QString makeModel = (h->make + u' ' + h->model).trimmed();
            QString id = (h->make + u' ' + h->model + u' ' + h->serial).simplified();
            if (id.isEmpty())
                id = h->name;
            list << QVariantMap{
                {QStringLiteral("name"), h->name},
                {QStringLiteral("id"), id},
                {QStringLiteral("title"), builtin ? tr("Built-in Display")
                                          : !makeModel.isEmpty() ? makeModel
                                          : !h->description.isEmpty() ? h->description : h->name},
                {QStringLiteral("builtin"), builtin},
                {QStringLiteral("enabled"), h->enabled},
                {QStringLiteral("width"), cur ? cur->width : 0},
                {QStringLiteral("height"), cur ? cur->height : 0},
                {QStringLiteral("refresh"), cur ? cur->refresh / 1000.0 : 0.0},
                {QStringLiteral("scale"), h->scale},
                {QStringLiteral("x"), h->x},
                {QStringLiteral("y"), h->y},
                {QStringLiteral("transform"), h->transform},
                {QStringLiteral("physicalWidth"), h->physicalWidth},
                {QStringLiteral("physicalHeight"), h->physicalHeight},
                {QStringLiteral("modes"), modeList},
                {QStringLiteral("preferredMode"), preferred},
                {QStringLiteral("currentMode"), current},
            };
        }
        const bool screens = !d->done || keyFor(list) != keyFor(d->outputs);
        d->done = true;
        if (list != d->outputs) {
            d->outputs = list;
            emit changed();
        }
        if (screens)
            emit screensChanged();
    };
    connect(&d->manager, &QWaylandClientExtension::activeChanged, this, &Displays::changed);
    d->manager.initialize();
}

Displays::~Displays() = default;

bool Displays::available() const { return d->manager.isActive() && d->done; }
QVariantList Displays::outputs() const { return d->outputs; }

QVariantList Displays::currentSetup() const
{
    QVariantList setup;
    for (const QVariant &v : d->outputs) {
        const QVariantMap o = v.toMap();
        QVariantMap m;
        for (const char *k : {"name", "enabled", "width", "height", "refresh", "scale", "x", "y", "transform"})
            m.insert(QLatin1String(k), o.value(QLatin1String(k)));
        setup << m;
    }
    return setup;
}

void Displays::apply(const QVariantList &setup, bool test)
{
    if (!available()) {
        emit finished(false, test);
        return;
    }
    auto config = std::make_unique<Config>(d->manager.create_configuration(d->serial));
    for (const auto &h : d->heads) {
        // This output's part of the setup, or its current state.
        QVariantMap want;
        for (const QVariant &v : setup) {
            if (v.toMap().value(QStringLiteral("name")).toString() == h->name)
                want = v.toMap();
        }
        const bool enabled = want.isEmpty() ? h->enabled : want.value(QStringLiteral("enabled"), true).toBool();
        if (!enabled) {
            config->disable_head(h->object());
            continue;
        }
        auto head = std::make_unique<ConfigHead>(config->enable_head(h->object()));
        if (want.isEmpty()) {
            if (Mode *m = h->modeFor(h->current))
                head->set_mode(m->object());
            head->set_position(h->x, h->y);
            head->set_scale(wl_fixed_from_double(h->scale));
            head->set_transform(h->transform);
        } else {
            // The mode closest to what was asked (same size, nearest refresh).
            const int w = want.value(QStringLiteral("width")).toInt();
            const int hgt = want.value(QStringLiteral("height")).toInt();
            const double hz = want.value(QStringLiteral("refresh")).toDouble();
            Mode *best = nullptr;
            for (const auto &m : h->modes) {
                if (m->width != w || m->height != hgt)
                    continue;
                if (!best || std::abs(m->refresh / 1000.0 - hz) < std::abs(best->refresh / 1000.0 - hz))
                    best = m.get();
            }
            if (!best)
                best = h->modeFor(h->current);
            if (best)
                head->set_mode(best->object());
            head->set_position(want.value(QStringLiteral("x"), h->x).toInt(), want.value(QStringLiteral("y"), h->y).toInt());
            head->set_scale(wl_fixed_from_double(qBound(0.5, want.value(QStringLiteral("scale"), h->scale).toDouble(), 4.0)));
            head->set_transform(want.value(QStringLiteral("transform"), h->transform).toInt());
        }
        config->heads.push_back(std::move(head));
    }
    Config *raw = config.get();
    raw->onResult = [this, raw, test](bool ok) {
        emit finished(ok, test);
        // Destroy it later: we are inside its own event handler.
        QMetaObject::invokeMethod(this, [this, raw] {
            d->pending.erase(std::remove_if(d->pending.begin(), d->pending.end(),
                                            [raw](const auto &c) { return c.get() == raw; }),
                             d->pending.end());
        }, Qt::QueuedConnection);
    };
    if (test)
        raw->test();
    else
        raw->apply();
    d->pending.push_back(std::move(config));
}

} // namespace Freesbee

#else // no Qt Wayland client

namespace Freesbee {

struct Displays::Private {};

Displays::Displays(QObject *parent) : QObject(parent), d(std::make_unique<Private>()) {}
Displays::~Displays() = default;
bool Displays::available() const { return false; }
QVariantList Displays::outputs() const { return {}; }
QVariantList Displays::currentSetup() const { return {}; }
void Displays::apply(const QVariantList &, bool test) { emit finished(false, test); }

} // namespace Freesbee

#endif
