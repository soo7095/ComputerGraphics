#pragma once
#include "Config.h"
class QWidget;
namespace scc {
// Modal editor returns a validated configuration draft, never mutates a running simulation.
bool editControllerGraphs(QWidget* parent,Config& draft);
}
