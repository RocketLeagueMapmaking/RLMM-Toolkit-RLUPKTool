#include "RLUPKTool.hpp"

QWidget& RLUPKTool::widget() {
    return mWidget;
}

// The title of the plugin's tab
QString RLUPKTool::name() const {
    return "RLUPKTool";
}

// Not used yet. The toolkit finds updates by the tag of the latest GitHub release.
int RLUPKTool::version() const {
    return 1;
}

// The toolkit does not call these four yet. Until it does, set things up in the constructor of
// the plugin or its widget, and clean up in the destructor.

void RLUPKTool::initialize() {}

void RLUPKTool::start() {}

void RLUPKTool::stop() {}

void RLUPKTool::shutdown() {}
