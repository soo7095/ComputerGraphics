#pragma once
#include "Simulation.h"
#include <optional>
namespace scc {
// Read-only review of recorded samples. Never integrate or extrapolate a run.
std::optional<size_t> reviewIndex(const std::vector<Sample>&,double t);
struct ReviewEvent {size_t index;std::string label;};
std::vector<ReviewEvent> reviewEvents(const std::vector<Sample>&,double decel=-2.0);
enum class TraceField {RunColor,Speed,Acceleration,TTC};
std::optional<double> traceValue(const Sample&,TraceField,bool lead=false);
std::vector<size_t> traceIndices(const std::vector<Sample>&,size_t maxPoints=4000);
}
