#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// The names of the categories, in the order of their buttons
QStringList packageCategories();

// One bit for each category that the package belongs to, in the same order. A package can be in
// several, such as the sounds of a map, or in none. The name is that of the file, without .upk.
quint32 categoriesOf(const QString& package);
