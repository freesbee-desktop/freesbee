#include "packages.h"

#include <QRegularExpression>

namespace Freesbee::Helper::Packages {

bool validName(const QString &name)
{
    static const QRegularExpression valid(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._+-]{0,99}$"));
    return valid.match(name).hasMatch();
}

QString refusal(const QJsonObject &plan, const QString &action)
{
    if (action != QLatin1String("remove"))
        return {};
    const QJsonArray packages = plan.value(QStringLiteral("packages")).toArray();
    for (const QJsonValue &value : packages) {
        const QJsonObject package = value.toObject();
        if (package.value(QStringLiteral("action")).toString() != QLatin1String("remove"))
            continue;
        const QString name = package.value(QStringLiteral("name")).toString();
        if (package.value(QStringLiteral("base")).toBool())
            return QStringLiteral("this would remove part of FreeBSD itself (%1)").arg(name);
        if (name == QLatin1String("pkg"))
            return QStringLiteral("this would remove pkg, which installs everything else");
        if (name == QLatin1String("freesbee") || name.startsWith(QLatin1String("freesbee-")))
            return QStringLiteral("this would remove Freesbee (%1)").arg(name);
    }
    return {};
}

QJsonArray missing(const QString &output, const QStringList &names)
{
    static const QRegularExpression notFound(
        QStringLiteral("(?:No packages available to install matching|No packages matched for pattern) '([^']+)'"));
    QJsonArray found;
    QRegularExpressionMatchIterator it = notFound.globalMatch(output);
    while (it.hasNext()) {
        const QString name = it.next().captured(1);
        if (names.contains(name) && !found.contains(name))
            found.append(name);
    }
    return found;
}

} // namespace Freesbee::Helper::Packages
