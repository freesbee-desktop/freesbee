#include "updatechecker.h"

#include <freesbee/freesbeesettings.h>
#include <systemhelper.h>

#include <QDateTime>

namespace {

const QString lastCheckKey = QStringLiteral("updates/lastCheck");
const QString availableKey = QStringLiteral("updates/available");
const QString autoKey = QStringLiteral("updates/automatic");

} // namespace

UpdateChecker::UpdateChecker(QObject *parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &UpdateChecker::checkIfDue);
}

void UpdateChecker::start()
{
    // Which boot environment is running, once: it only changes on reboot.
    helper()->query(QStringLiteral("be.list"));
    // The network is often not up yet right after login.
    QTimer::singleShot(firstCheckMinutes * 60 * 1000, this, [this] {
        checkIfDue();
        m_timer.start(60 * 60 * 1000);
    });
}

SystemHelper *UpdateChecker::helper()
{
    if (m_helper)
        return m_helper;
    m_helper = new SystemHelper(this);
    connect(m_helper, &SystemHelper::finished, this,
            [this](const QString &op, bool ok, const QString &error, const QVariantMap &data) {
        auto *settings = Freesbee::Settings::instance();
        if (op == QLatin1String("updates.check")) {
            m_checking = false;
            if (!ok) {
                qInfo("freesbee: looking for updates: %s", qPrintable(error));
                return;
            }
            const int count = int(data.value(QStringLiteral("packages")).toList().size());
            const int before = settings->value(availableKey, 0).toInt();
            settings->setValue(availableKey, count, 0);
            if (count > before)
                emit found(count);
            settings->setValue(lastCheckKey, QDateTime::currentDateTimeUtc().toString(Qt::ISODate), QString());
        } else if (op == QLatin1String("be.list") && ok) {
            QString running;
            bool isDefault = true;
            const QVariantList list = data.value(QStringLiteral("bootEnvironments")).toList();
            for (const QVariant &value : list) {
                const QVariantMap be = value.toMap();
                if (be.value(QStringLiteral("now")).toBool()) {
                    running = be.value(QStringLiteral("name")).toString();
                    isDefault = be.value(QStringLiteral("next")).toBool();
                }
            }
            const QString other = isDefault ? QString() : running;
            if (other != m_otherBootEnvironment) {
                m_otherBootEnvironment = other;
                emit otherBootEnvironmentChanged();
            }
        }
    });
    return m_helper;
}

void UpdateChecker::checkIfDue()
{
    auto *settings = Freesbee::Settings::instance();
    if (!settings->value(autoKey, true).toBool())
        return;
    const QDateTime last = QDateTime::fromString(settings->value(lastCheckKey, QString()).toString(), Qt::ISODate);
    // A clock set back makes "last" look ahead: look then too.
    const QDateTime now = QDateTime::currentDateTimeUtc();
    if (last.isValid() && last <= now && last.secsTo(now) < 24 * 60 * 60)
        return;
    check();
}

void UpdateChecker::check()
{
    if (m_checking)
        return;
    m_checking = true;
    helper()->query(QStringLiteral("updates.check"));
}
