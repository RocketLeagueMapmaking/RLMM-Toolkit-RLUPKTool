#pragma once

#include <QSettings>

#include "PluginManifest.hpp"

// Not next to the DLL, because the toolkit deletes that folder when it updates the plugin.
inline QSettings settings() {
    return QSettings("RLMM", PluginManifest::ID);
}
