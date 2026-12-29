#pragma once

#include <QObject>
#include <QString>

#include "RLUPKToolWidget.hpp"
#include "RLMMInterface.hpp"

// What RLMM Toolkit loads: it creates one of these and shows widget() in a tab called name().
class RLUPKTool : public QObject, public RLMMInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "com.rlmm.RLMMInterface/1.0")
    Q_INTERFACES(RLMMInterface)

public:
    QWidget& widget() override;
    QString name() const override;
    int version() const override;

    void initialize() override;
    void start() override;
    void stop() override;
    void shutdown() override;

private:
    // The plugin owns its widget. The toolkit only borrows it for the tab.
    RLUPKToolWidget mWidget;
};
