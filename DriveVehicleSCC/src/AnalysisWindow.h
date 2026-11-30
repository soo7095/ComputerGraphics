#pragma once
#include "PlotWidget.h"
namespace scc {
// Modal: references are valid throughout because live simulation is paused.
void openAnalysisWindow(QWidget* parent,std::vector<RunView> runs);
}
