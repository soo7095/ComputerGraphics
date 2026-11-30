#pragma once
#include <QString>
#include <functional>
class QWidget;
namespace scc {
// The callback receives a saved absolute .sccroad path, its arc length and width;
// caller stages the configuration but does not change the running simulation.
void openRoadEditor(QWidget* parent,const QString& initialPath,
                    const std::function<void(const QString&,double,double)>& apply);
}
