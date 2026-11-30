#include "Simulation.h"
#include "SignalRegistry.h"
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace scc;
static void check(bool b,const char*m){if(!b)throw std::runtime_error(m);}
int main(int argc,char**argv){try{
 check(argc==2,"config argument");auto c=Config::load(argv[1]);c.validate();
 // Regression: lateral subsystem OFF must not alter straight-line coordinate behavior.
 Simulation base(c);base.run();for(const auto&s:base.records()){
  check(s.lateral.x==s.egoS&&s.lateral.y==0&&s.lateral.yaw==0,"disabled lateral state");
 }
 auto manual=c;manual.values["scenario.lateral_mode"]="1";manual.values["scenario.steer_angle_deg"]="2";
 manual.values["scenario.lead_enabled"]="0";manual.values["run.duration"]="6";
 Simulation turn(manual);turn.run();auto st=turn.current().lateral;
 check(st.y>0.5&&st.yaw>0.01&&st.yawRate>0,"positive steering gives left turn");
 check(std::isfinite(st.ay)&&std::isfinite(st.vy),"finite tire and yaw response");
 auto zero=manual;zero.values["scenario.steer_angle_deg"]="0";Simulation straight(zero);straight.run();
 check(std::abs(straight.current().lateral.y)<1e-9&&std::abs(straight.current().lateral.yaw)<1e-9,"zero steer travels straight");
 // Path tracking, S-shaped reference on a widened straight roadway.
 auto tracking=c;tracking.values["scenario.lateral_mode"]="2";
 tracking.values["scenario.lead_enabled"]="0";
 tracking.values["road.width"]="12";
 tracking.values["road.path_amplitude_m"]="2";
 tracking.values["road.path_wavelength_m"]="140";
 tracking.values["run.duration"]="15";
 tracking.values["scc.set_speed_kmh"]="36";
 Simulation path(tracking);path.run();double maxAbsY=0,maxAbsR=0;
 for(const auto&s:path.records()){maxAbsY=std::max(maxAbsY,std::abs(s.lateral.y));maxAbsR=std::max(maxAbsR,std::abs(s.lateral.yawRate));
  check(std::isfinite(s.lateral.y)&&std::isfinite(s.lateral.trackingError),"finite tracking output");
  check(std::abs(s.lateral.steer)<=tracking.d("scc.steer_max_deg")*3.141592653589793/180+1e-9,"steer saturated");}
 check(maxAbsY>.2&&maxAbsR>.002,"S-path influences steering and motion");
 check(std::abs(path.current().lateral.trackingError)<3,"plausible path following bound");
 // Invalid configuration
 auto bad=tracking;bad.values["vehicle.yaw_inertia_kgm2"]="-1";bool rejected=false;try{bad.validate();}catch(...){rejected=true;}check(rejected,"inertia validation");
 check(signal("lat.r")&&signal("lat.ey")&&signal("lat.steer"),"new signal registration");
 std::cout<<"PASS lateral: disabled regression, manual steer, tracking, bounds, validation, signals; max |Y|="<<maxAbsY<<" max |r|="<<maxAbsR<<"\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
