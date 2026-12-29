#pragma once

#include <QList>
#include <QRegularExpression>
#include <QString>

struct PackageCategory {
    QString name;
    QString icon;                  // For toolkitIcon()
    QRegularExpression pattern;    // Matches the names of its packages
};

// In the order of their buttons
const QList<PackageCategory>& packageCategories();

// One bit for each category that the package belongs to, in the same order. A package can be in
// several, such as the sounds of a map, or in none. The name is that of the file, without .upk.
quint32 categoriesOf(const QString& package);
