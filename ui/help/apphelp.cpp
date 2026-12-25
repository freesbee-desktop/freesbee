#include "apphelp.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>

bool AppHelp::open(const QString &page) const
{
    // Installed, freesbee-help is in PATH; in the build tree it sits next to
    // the other apps (build/apps/help).
    QString program = QStandardPaths::findExecutable(QStringLiteral("freesbee-help"));
    const QString sibling = QCoreApplication::applicationDirPath() + QStringLiteral("/../help/freesbee-help");
    if (program.isEmpty() && QFileInfo(sibling).isExecutable())
        program = sibling;
    if (program.isEmpty()) {
        qWarning("freesbee: freesbee-help is not installed");
        return false;
    }
    QStringList args;
    if (!page.isEmpty())
        args << page;
    return QProcess::startDetached(program, args, QDir::homePath());
}
