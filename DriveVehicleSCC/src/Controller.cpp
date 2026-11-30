#include "Controller.h"
namespace scc {
SccOutput SCCController::step(const Config& c,const Observation&o){
 auto p=[&](const char*k){return c.d(std::string("scc.")+k);}; SccOutput r;
 double rd=o.valid?o.gap:0, vp=o.valid?o.leadV:0, rdset=o.valid?p("time_gap")*vp+p("safety_gap"):0, vset=p("set_speed_kmh")/3.6;
 double f=clamp(o.egoV*3.6/p("low_speed_kmh"),0,1);
 r.krd=p("krd")*(p("krd_low_multiplier")+(1-p("krd_low_multiplier"))*f);r.krv=p("krv")*(p("krv_low_multiplier")+(1-p("krv_low_multiplier"))*f);
 r.desiredGap=rdset;r.cruise=(vset-o.egoV)/std::max(vset,p("cruise_min_speed"))*p("cruise_gain");if(vset==0&&o.egoV<p("cruise_stop_speed"))r.cruise=p("stop_ax");
 r.follow=-(r.krd*(rdset-rd)+r.krv*(vp-o.egoV)); double rv=vp-o.egoV;
 r.ttc=rv==0?std::numeric_limits<double>::infinity():std::abs(rd/rv);
 // Stateflow chart_1053: default Cruise; parent Follow exit has priority over child transitions.
 bool exitFollow=rd>p("rd_upper")||vset<vp||!o.valid||r.follow>r.cruise;
 bool stop=(rd<p("stop_gap")&&vp<p("stop_target_speed"))||(vp<p("stop_target_speed")&&o.egoV<p("stop_ego_speed"));
 if(first_)first_=false;
 else switch(mode_){
 case Mode::Cruise: if(rd<=p("rd_lower")&&vset>=vp&&o.valid&&r.follow<0&&r.follow<r.cruise)mode_=Mode::Follow;break;
 case Mode::Follow: if(exitFollow)mode_=Mode::Cruise;else if(stop)mode_=Mode::Stop;else if(rv<0&&r.ttc<p("ttc_threshold")&&o.gap>p("aeb_entry_front"))mode_=Mode::AEB;break;
 case Mode::Stop:if(exitFollow)mode_=Mode::Cruise;else if((rd>p("stop_gap")&&vp>p("restart_target_speed"))||(rd>p("restart_gap")&&vp<p("restart_target_speed")))mode_=Mode::Follow;break;
 case Mode::AEB:if((rd<p("aeb_stop_gap")&&vp<p("stop_target_speed"))||(vp<p("stop_target_speed")&&o.egoV<p("stop_ego_speed"))||((rd>p("aeb_restart_gap")&&vp>p("restart_target_speed"))&&o.egoV<p("stop_ego_speed")))mode_=Mode::Stop;break;
 }
 r.mode=mode_;r.aeb=mode_==Mode::AEB;r.raw=mode_==Mode::Cruise?r.cruise:mode_==Mode::Follow?r.follow:mode_==Mode::Stop?p("stop_ax"):p("aeb_ax");r.desired=clamp(dead(r.raw,p("dead_low"),p("dead_high")),p("ax_min"),p("ax_max"));return r;
}
PedalOutput GasBrakeController::step(const Config& c,double desired,double actual,double speed){
 auto p=[&](const char*k){return c.d(std::string("pedal.")+k);}; bool stopped=speed<=p("reset_speed");if(stopped&&!wasStopped_)integral_=0;wasStopped_=stopped;
 double e=(desired-actual)/9.81;PedalOutput r;r.integral=integral_;r.raw=p("kp")*e+integral_;r.saturated=clamp(r.raw,p("output_min"),p("output_max"));
 // Strictly proper H(z)=b/(z-a): output old filter state, then update state.
 r.filtered=filter_;double u=dead(filter_,p("dead_low"),p("dead_high"));r.gas=clamp(u,0,1);r.brake=clamp(-u,0,1);
 integral_+=c.d("run.controller_dt")*p("ki")*(e-p("aw")*(r.raw-r.saturated));filter_=p("filter_a")*filter_+p("filter_b")*r.saturated;return r;
}
}
