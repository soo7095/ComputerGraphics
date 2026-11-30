#pragma once
#include "Config.h"
#include <limits>
namespace scc {
enum class Mode {Cruise=1,Follow,Stop,AEB};
inline const char* modeName(Mode m){switch(m){case Mode::Cruise:return "CRUISE";case Mode::Follow:return "FOLLOW";case Mode::Stop:return "STOP";default:return "AEB";}}
struct Observation {double egoV=0, egoA=0, leadV=0, gap=0, relativeV=0;bool valid=false;};
struct SccOutput { double raw=0, desired=0, desiredGap=0, cruise=0, follow=0, krd=0, krv=0, ttc=std::numeric_limits<double>::infinity(); Mode mode=Mode::Cruise; bool aeb=false;};
class SCCController {Mode mode_=Mode::Cruise; bool first_=true;public: void reset(){mode_=Mode::Cruise;first_=true;} SccOutput step(const Config&,const Observation&);};
struct PedalOutput {double gas=0,brake=0,raw=0,saturated=0,filtered=0,integral=0;};
class GasBrakeController {double integral_=0,filter_=0;bool wasStopped_=false;public:void reset(){integral_=filter_=0;wasStopped_=false;} PedalOutput step(const Config&,double desired,double actual,double speed);};
}
