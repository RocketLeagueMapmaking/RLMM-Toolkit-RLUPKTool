#pragma once

// Who this plugin is. RLMM Toolkit reads it before it starts the plugin.
namespace PluginManifest {

// For the log, the settings and the toolkit. Only letters, digits and underscores, and different from
// the ID of all other plugins. Do not change it after a release, or users lose their settings.
constexpr char ID[] = "RLUPKTool";

// The plugin's tab
constexpr char TITLE[] = "RLUPKTool";

constexpr char AUTHOR[] = "spencerarrasmith";

// Do not edit this. The build fills it in: the tag for releases, and 0.0.0-dev for all other builds.
constexpr char VERSION[] = PLUGIN_VERSION;

// One line, for the tooltip in the Plugins tab
constexpr char DESCRIPTION[] = "Decrypts and decompresses Rocket League's packages";

// What About > View Readme opens. Plugins that are installed from GitHub get their readme there instead.
constexpr char WEBSITE[] = "https://github.com/spencerarrasmith/RLMM-Toolkit-RLUPKTool";

// The minimum version of the toolkit. Newer ones work as well.
constexpr char TOOLKIT_VERSION_MIN[] = "0.8.0";

// For the tab, one of the 16 px icons on https://oclero.github.io/qlementine-icons. Can be empty.
constexpr char ICON[] = "action/unlock";

}
