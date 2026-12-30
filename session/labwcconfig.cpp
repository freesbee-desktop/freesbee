#include "labwcconfig.h"

#include <freesbee/freesbeesettings.h>

#include <QDir>
#include <QDomDocument>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>

namespace Freesbee::LabwcConfig {

namespace {

Settings *settings() { return Settings::instance(); }

QString text(const QString &key)
{
    return settings()->value(key, QString()).toString().trimmed();
}

// Writes the file only when its content changes; true when it did.
bool update(const QString &path, const QByteArray &content, bool executable, QString *error, bool *failed)
{
    QFile current(path);
    if (current.open(QIODevice::ReadOnly) && current.readAll() == content) {
        current.close();
        if (!executable || QFileInfo(path).isExecutable())
            return false;
    }
    current.close();
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size() || !file.commit()) {
        if (error)
            *error = QStringLiteral("cannot write %1").arg(path);
        *failed = true;
        return false;
    }
    if (executable)
        QFile::setPermissions(path, QFile::permissions(path) | QFileDevice::ExeOwner | QFileDevice::ExeUser
                                        | QFileDevice::ExeGroup | QFileDevice::ExeOther);
    return true;
}

// The child element with this tag (and attribute value, when given),
// created at the end of parent when missing.
QDomElement child(QDomDocument &doc, QDomElement parent, const QString &tag,
                  const QString &attribute = {}, const QString &value = {})
{
    for (QDomElement e = parent.firstChildElement(tag); !e.isNull(); e = e.nextSiblingElement(tag)) {
        if (attribute.isEmpty() || e.attribute(attribute) == value)
            return e;
    }
    QDomElement e = doc.createElement(tag);
    if (!attribute.isEmpty())
        e.setAttribute(attribute, value);
    parent.appendChild(e);
    return e;
}

void setText(QDomDocument &doc, QDomElement parent, const QString &tag, const QString &value)
{
    QDomElement e = child(doc, parent, tag);
    while (e.hasChildNodes())
        e.removeChild(e.firstChild());
    e.appendChild(doc.createTextNode(value));
}

QString yesNo(bool on) { return on ? QStringLiteral("yes") : QStringLiteral("no"); }

// rc.xml: the template with Settings' keyboard and pointer choices.
QByteArray rcXml(const QByteArray &templ, QString *error)
{
    QDomDocument doc;
    const auto parsed = doc.setContent(templ);
    if (!parsed) {
        if (error)
            *error = QStringLiteral("rc.xml: %1 (line %2)").arg(parsed.errorMessage).arg(parsed.errorLine);
        return {};
    }
    QDomElement root = doc.documentElement();

    // Dark mode: freesbee's dark theme. Only in place of freesbee's own, so a
    // theme the user picked in their copy of rc.xml stays.
    const QDomElement theme = root.firstChildElement(QStringLiteral("theme"));
    if (settings()->darkMode()
        && theme.firstChildElement(QStringLiteral("name")).text().trimmed() == QLatin1String("freesbee"))
        setText(doc, theme, QStringLiteral("name"), QStringLiteral("freesbee-dark"));

    if (settings()->contains(QStringLiteral("keyboard/repeatRate")) || settings()->contains(QStringLiteral("keyboard/repeatDelay"))) {
        QDomElement keyboard = child(doc, root, QStringLiteral("keyboard"));
        if (settings()->contains(QStringLiteral("keyboard/repeatRate")))
            setText(doc, keyboard, QStringLiteral("repeatRate"),
                    QString::number(qBound(1, settings()->value(QStringLiteral("keyboard/repeatRate"), 25).toInt(), 100)));
        if (settings()->contains(QStringLiteral("keyboard/repeatDelay")))
            setText(doc, keyboard, QStringLiteral("repeatDelay"),
                    QString::number(qBound(100, settings()->value(QStringLiteral("keyboard/repeatDelay"), 600).toInt(), 2000)));
    }

    // labwc's device categories: "non-touch" is mice and trackballs.
    struct Device { const char *prefix; const char *category; };
    for (const Device &d : {Device{"mouse/", "non-touch"}, Device{"touchpad/", "touchpad"}}) {
        const QString prefix = QLatin1String(d.prefix);
        QList<QPair<QString, QString>> options;
        auto key = [&](const char *name) { return prefix + QLatin1String(name); };
        if (settings()->contains(key("speed")))
            options << qMakePair(QStringLiteral("pointerSpeed"),
                                 QString::number(qBound(-1.0, settings()->value(key("speed"), 0.0).toDouble(), 1.0), 'f', 2));
        if (settings()->contains(key("naturalScroll")))
            options << qMakePair(QStringLiteral("naturalScroll"), yesNo(settings()->value(key("naturalScroll"), false).toBool()));
        if (settings()->contains(key("leftHanded")))
            options << qMakePair(QStringLiteral("leftHanded"), yesNo(settings()->value(key("leftHanded"), false).toBool()));
        if (settings()->contains(key("tap")))
            options << qMakePair(QStringLiteral("tap"), yesNo(settings()->value(key("tap"), true).toBool()));
        if (settings()->contains(key("disableWhileTyping")))
            options << qMakePair(QStringLiteral("disableWhileTyping"), yesNo(settings()->value(key("disableWhileTyping"), true).toBool()));
        const QString click = text(key("clickMethod"));
        if (click == QLatin1String("clickfinger") || click == QLatin1String("buttonAreas") || click == QLatin1String("none"))
            options << qMakePair(QStringLiteral("clickMethod"), click);
        if (options.isEmpty())
            continue;
        QDomElement device = child(doc, child(doc, root, QStringLiteral("libinput")), QStringLiteral("device"),
                                   QStringLiteral("category"), QLatin1String(d.category));
        for (const auto &[name, value] : std::as_const(options))
            setText(doc, device, name, value);
    }

    QByteArray out = doc.toByteArray(2);
    // A note at the top, after the XML declaration if there is one.
    const QByteArray note = "<!-- Generated by freesbee (freesbee-labwc-config) from its labwc files and\n"
                            "     ~/.config/freesbee/settings.ini. Edits here are lost: copy\n"
                            "     freesbee's labwc files to ~/.config/freesbee/labwc/ and edit those. -->\n";
    if (out.startsWith("<?xml")) {
        const qsizetype end = out.indexOf('\n') + 1;
        out.insert(end, note);
    } else {
        out.prepend(note);
    }
    return out;
}

// environment: the template's, then the keyboard layout from Settings
// (later lines win).
QByteArray environment(const QByteArray &templ)
{
    QByteArray out = templ;
    if (!out.isEmpty() && !out.endsWith('\n'))
        out += '\n';
    auto add = [&](const char *var, const QString &key) {
        const QString value = text(key);
        // One line, no shell tricks: labwc reads NAME=value literally.
        if (!value.isEmpty() && !value.contains(u'\n'))
            out += QByteArray(var) + '=' + value.toUtf8() + '\n';
    };
    add("XKB_DEFAULT_LAYOUT", QStringLiteral("keyboard/layouts"));
    add("XKB_DEFAULT_VARIANT", QStringLiteral("keyboard/variants"));
    add("XKB_DEFAULT_OPTIONS", QStringLiteral("keyboard/options"));
    return out;
}

} // namespace

QString templateDir()
{
    const QString user = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                       + QStringLiteral("/freesbee/labwc");
    if (QFileInfo::exists(user + QStringLiteral("/rc.xml")))
        return user;
    return QStringLiteral(FREESBEE_LABWC_CONFIG_DIR);
}

QString outputDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation)
         + QStringLiteral("/freesbee/labwc");
}

Result write(const QString &templ, const QString &out, QString *error)
{
    QFile rc(templ + QStringLiteral("/rc.xml"));
    if (!rc.open(QIODevice::ReadOnly)) {
        if (error)
            *error = QStringLiteral("cannot read %1").arg(rc.fileName());
        return Result::Failed;
    }
    const QByteArray rcOut = rcXml(rc.readAll(), error);
    if (rcOut.isEmpty())
        return Result::Failed;

    if (!QDir().mkpath(out)) {
        if (error)
            *error = QStringLiteral("cannot create %1").arg(out);
        return Result::Failed;
    }

    bool changed = false, failed = false;
    QByteArray envTemplate;
    // Every other file (autostart, menu.xml, shutdown…) as it is.
    const QFileInfoList files = QDir(templ).entryInfoList(QDir::Files);
    for (const QFileInfo &f : files) {
        const QString name = f.fileName();
        QFile in(f.absoluteFilePath());
        if (!in.open(QIODevice::ReadOnly))
            continue;
        if (name == QLatin1String("rc.xml"))
            continue;
        if (name == QLatin1String("environment")) {
            envTemplate = in.readAll();
            continue;
        }
        changed |= update(out + u'/' + name, in.readAll(), f.isExecutable(), error, &failed);
    }
    // Files gone from the template go from the output too.
    for (const QFileInfo &f : QDir(out).entryInfoList(QDir::Files)) {
        const QString name = f.fileName();
        if (name != QLatin1String("rc.xml") && name != QLatin1String("environment")
            && !QFileInfo::exists(templ + u'/' + name)) {
            QFile::remove(f.absoluteFilePath());
            changed = true;
        }
    }
    changed |= update(out + QStringLiteral("/rc.xml"), rcOut, false, error, &failed);
    const QByteArray env = environment(envTemplate);
    if (env.isEmpty()) {
        if (QFile::exists(out + QStringLiteral("/environment"))) {
            QFile::remove(out + QStringLiteral("/environment"));
            changed = true;
        }
    } else {
        changed |= update(out + QStringLiteral("/environment"), env, false, error, &failed);
    }

    if (failed)
        return Result::Failed;
    return changed ? Result::Written : Result::Unchanged;
}

bool reconfigure()
{
    if (qEnvironmentVariableIsEmpty("LABWC_PID"))
        return false;
    return QProcess::startDetached(QStringLiteral("labwc"), {QStringLiteral("--reconfigure")});
}

} // namespace Freesbee::LabwcConfig
