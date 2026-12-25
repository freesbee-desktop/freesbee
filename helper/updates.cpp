#include "updates.h"

#include <QRegularExpression>

#include <algorithm>

namespace Freesbee::Helper::Updates {

namespace {

bool isBase(const QString &name, const QString &repository)
{
    return name.startsWith(QLatin1String("FreeBSD-")) || repository.contains(QLatin1String("base"), Qt::CaseInsensitive);
}

} // namespace

QJsonObject parseUpgradePlan(const QString &output)
{
    // Sections ("Installed packages to be UPGRADED:") then tab-indented lines:
    //   curl: 8.5.0 -> 8.6.0 [FreeBSD]
    //   libfoo: 1.0 [FreeBSD]
    //   bar-1.0 [FreeBSD] (options changed)
    static const QRegularExpression section(QStringLiteral("^\\S.* to be (UPGRADED|INSTALLED|REINSTALLED|REMOVED|DOWNGRADED):\\s*$"));
    static const QRegularExpression change(QStringLiteral("^\\s+([^\\s:]+): (\\S+) -> (\\S+)(?: \\[([^\\]]+)\\])?"));
    static const QRegularExpression single(QStringLiteral("^\\s+([^\\s:]+): (\\S+)(?: \\[([^\\]]+)\\])?"));
    static const QRegularExpression reinstall(QStringLiteral("^\\s+(\\S+)-([^-\\s]+)(?: \\[([^\\]]+)\\])?"));
    static const QRegularExpression download(QStringLiteral("^(\\S+ \\S?i?B) to be downloaded"));

    QJsonArray packages;
    QString action, size;
    bool restart = false;
    const QStringList lines = output.split(u'\n');
    for (const QString &line : lines) {
        if (const QRegularExpressionMatch m = section.match(line); m.hasMatch()) {
            static const QHash<QString, QString> actions{
                {QStringLiteral("UPGRADED"), QStringLiteral("upgrade")},
                {QStringLiteral("INSTALLED"), QStringLiteral("install")},
                {QStringLiteral("REINSTALLED"), QStringLiteral("reinstall")},
                {QStringLiteral("REMOVED"), QStringLiteral("remove")},
                {QStringLiteral("DOWNGRADED"), QStringLiteral("downgrade")},
            };
            action = actions.value(m.captured(1));
            continue;
        }
        if (const QRegularExpressionMatch m = download.match(line); m.hasMatch()) {
            size = m.captured(1);
            continue;
        }
        if (line.trimmed().isEmpty() || !line.at(0).isSpace()) {
            if (!line.trimmed().isEmpty())
                action.clear();  // the list ended
            continue;
        }
        if (action.isEmpty())
            continue;
        QString name, from, to, repository;
        if (const QRegularExpressionMatch m = change.match(line); m.hasMatch()) {
            name = m.captured(1); from = m.captured(2); to = m.captured(3); repository = m.captured(4);
        } else if (const QRegularExpressionMatch m = single.match(line); m.hasMatch()) {
            name = m.captured(1); repository = m.captured(3);
            (action == QLatin1String("remove") ? from : to) = m.captured(2);
        } else if (const QRegularExpressionMatch m = reinstall.match(line); m.hasMatch()) {
            name = m.captured(1); from = to = m.captured(2); repository = m.captured(3);
        } else {
            continue;
        }
        const bool base = isBase(name, repository);
        restart = restart || base;
        packages.append(QJsonObject{{QStringLiteral("name"), name}, {QStringLiteral("from"), from},
                                    {QStringLiteral("to"), to}, {QStringLiteral("action"), action},
                                    {QStringLiteral("base"), base}});
    }
    return {{QStringLiteral("packages"), packages}, {QStringLiteral("download"), size},
            {QStringLiteral("restart"), restart}};
}

bool upgradedBase(const QString &output)
{
    // "[3/9] Upgrading FreeBSD-kernel-generic from 15.2p1 to 15.2p2..."
    static const QRegularExpression step(QStringLiteral("^\\[\\d+/\\d+\\] (Upgrading|Installing|Reinstalling|Deinstalling|Downgrading) FreeBSD-"),
                                         QRegularExpression::MultilineOption);
    return step.match(output).hasMatch();
}

QJsonArray parseBootEnvironments(const QString &output)
{
    QJsonArray list;
    const QStringList lines = output.split(u'\n', Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QStringList fields = line.split(u'\t');
        if (fields.size() < 5 || !validName(fields[0]))
            continue;
        const QString active = fields[1];
        list.append(QJsonObject{{QStringLiteral("name"), fields[0]},
                                {QStringLiteral("now"), active.contains(u'N')},
                                {QStringLiteral("next"), active.contains(u'R')},
                                {QStringLiteral("space"), fields[3]},
                                {QStringLiteral("created"), fields[4]}});
    }
    return list;
}

QStringList toPrune(const QJsonArray &bootEnvironments, int keep)
{
    QStringList ours, all;
    for (const QJsonValue &value : bootEnvironments) {
        const QJsonObject be = value.toObject();
        const QString name = be.value(QStringLiteral("name")).toString();
        if (!name.startsWith(QLatin1String(prefix)))
            continue;
        all << name;
        if (!be.value(QStringLiteral("now")).toBool() && !be.value(QStringLiteral("next")).toBool())
            ours << name;
    }
    // Names sort by date. Room for the one about to be made.
    std::sort(ours.begin(), ours.end());
    QStringList prune;
    qsizetype count = all.size();
    for (const QString &name : std::as_const(ours)) {
        if (count < keep)
            break;
        prune << name;
        --count;
    }
    return prune;
}

QString newName(const QDateTime &when)
{
    return QLatin1String(prefix) + when.toString(QStringLiteral("yyyy-MM-dd-HHmm"));
}

bool validName(const QString &name)
{
    static const QRegularExpression shape(QStringLiteral("^[A-Za-z0-9][A-Za-z0-9._+-]{0,63}$"));
    return shape.match(name).hasMatch();
}

} // namespace Freesbee::Helper::Updates
