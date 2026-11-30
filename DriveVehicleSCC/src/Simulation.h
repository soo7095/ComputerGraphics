#pragma once
#include "Vehicle.h"
#include "Lateral.h"
#include "Controller.h"
#include "ControllerGraph.h"
#include "City.h"
#include <cstdint>
#include <vector>
namespace scc {
struct Sample {double t=0,egoS=0,egoV=0,egoA=0,leadS=0,leadV=0,leadA=0,rd=0,rv=0;bool valid=false,leadPresent=false;SccOutput scc;PedalOutput pedal;VehicleState vehicle;LateralState lateral;CitySnapshot city;bool cityMode=false;double signalGap=1e6;};
struct Metrics {double minGap=0,rmseGap=0,minTTC=0,maxDecel=0,maxJerk=0;size_t validCount=0;bool collision=false;};
class Simulation {Config c_;VehicleDynamics vehicle_;LateralDynamics lateral_;SCCController scc_;GasBrakeController pedal_;std::unique_ptr<GraphEngine> upperGraph_,pedalGraph_;Table profile_;std::uint64_t tick_=0,ctrlTicks_=10;double leadS_=0,leadV_=0,leadA_=0,dt_=0;SccOutput output_;PedalOutput command_;bool done_=false;std::string reason_;Sample current_{};std::vector<Sample> records_;
 std::unique_ptr<CityTraffic> city_; double cityClock_=0;
 void observe();void finish(const std::string&);public:explicit Simulation(const Config& c){reset(c);}void reset(const Config&);void enableCity(const CityDocument&);bool cityMode()const{return bool(city_);}void step();void run();const Sample& current()const{return current_;}const auto& records()const{return records_;}const Config& config()const{return c_;}bool done()const{return done_;}const std::string& reason()const{return reason_;}Metrics metrics()const;void saveCsv(const std::string&)const;void saveCityTrafficCsv(const std::string&)const;};
}
