#include "RLUPKTool.hpp"

#include "RLUPKToolWidget.hpp"
#include "PluginManifest.hpp"

RLUPKTool::RLUPKTool() = default;
RLUPKTool::~RLUPKTool() = default;

// Edit PluginManifest.hpp instead of this
QVariantMap RLUPKTool::manifest() const {
    return {
        { "id", PluginManifest::ID },
        { "title", PluginManifest::TITLE },
        { "author", PluginManifest::AUTHOR },
        { "version", PluginManifest::VERSION },
        { "description", PluginManifest::DESCRIPTION },
        { "website", PluginManifest::WEBSITE },
        { "toolkitVersionMin", PluginManifest::TOOLKIT_VERSION_MIN },
        { "icon", PluginManifest::ICON },
    };
}

QWidget* RLUPKTool::start() {
    mWidget = std::make_unique<RLUPKToolWidget>();
    return mWidget.get();
}

void RLUPKTool::stop() {
    mWidget.reset();
}
