#pragma once

#include <QObject>
#include <QVariantMap>

#include <memory>

#include "RLMMInterface.hpp"

class RLUPKToolWidget;

// What RLMM Toolkit loads. RLMMInterface.hpp explains when it calls what.
class RLUPKTool : public QObject, public RLMMInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID RLMMInterface_iid)
    Q_INTERFACES(RLMMInterface)

public:
    RLUPKTool();
    ~RLUPKTool();

    QVariantMap manifest() const override;
    QWidget* start() override;
    void stop() override;

private:
    std::unique_ptr<RLUPKToolWidget> mWidget;    // Only exists between start() and stop()
};
