#pragma once

#include <QList>

// One app on the Packages app's Discover page (featured.cpp).
struct FeaturedApp
{
    const char *name;       // pkg name
    const char *title;      // the app's name
    const char *summary;    // English; translate with QCoreApplication::translate("Featured", …)
    const char *category;   // the same
    const char *glyph;      // Icons.<glyph>
};

extern const QList<FeaturedApp> featuredApps;
