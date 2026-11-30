#pragma once
#include "Simulation.h"
#include <functional>
#include <string>
#include <vector>
namespace scc {
// Display units are declared here, independently of simulator SI units.
struct Signal {std::string id, group, label, unit; bool discrete=false; std::function<double(const Sample&,const Config&)> value;};
const std::vector<Signal>& signalRegistry();
const Signal* signal(const std::string& id);
struct RangeStats {size_t count=0; double min=0,max=0,mean=0,rms=0;};
// Index is needed only for derived signals such as finite-difference jerk.
double signalValue(const Signal&,const std::vector<Sample>&,size_t,const Config&);
RangeStats signalStats(const Signal&,const std::vector<Sample>&,const Config&,double from,double to);
}
