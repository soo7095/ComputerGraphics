#include "Config.h"
#include "ControllerGraph.h"
#include "RoadGeometry.h"
#include <set>
namespace scc {
void Config::validate()const{
 const std::set<std::string> tables={"scenario.profile","engine.full_map","engine.drag_map","engine.converter_k","engine.converter_mu","engine.shift_map","engine.gear_ratios"};
 for(auto& p:values)if(!tables.count(p.first)&&!graphKey(p.first)&&!isOptionalRoadFileKey(p.first))d(p.first);
 auto req=[&](bool b,const char* msg){if(!b)throw std::runtime_error(msg);};
 auto pos=[&](const char*k){req(d(k)>0,k);};
 for(auto k:{"run.physics_dt","run.controller_dt","run.render_dt","run.duration","road.length","road.width","vehicle.length","vehicle.width","vehicle.height","vehicle.track_front","vehicle.track_rear","vehicle.area","vehicle.body_mass","vehicle.wheel_front_mass","vehicle.wheel_rear_mass","vehicle.wheel_inertia_front","vehicle.wheel_inertia_rear","engine.inertia","engine.idle_rpm","engine.exponent","engine.final_ratio","engine.lock_coupling","brake.pedal_force","brake.pressure_gain","brake.build_time","brake.front_gain","brake.rear_gain","tire.radius","tire.nom_radius","tire.width","tire.relax_length","tire.B","tire.C","tire.low_speed","scc.low_speed_kmh","scc.cruise_min_speed","scc.object_range"})pos(k);
 for(auto k:{"vehicle.carrier_front_mass","vehicle.carrier_rear_mass","vehicle.extra_mass","vehicle.cd","vehicle.air_density","tire.rolling_factor","brake.response_delay","engine.shift_delay","scc.safety_gap","scc.time_gap","pedal.kp","pedal.ki","pedal.aw","pedal.reset_speed","scenario.ego_speed_kmh","scenario.lead_speed_kmh","scc.set_speed_kmh"})req(d(k)>=0,k);
 auto dt=d("run.physics_dt");req(dt<=.001,"physics_dt must be <= 0.001 s for this wheel model");for(auto k:{"run.controller_dt","run.render_dt"}){auto n=d(k)/dt;req(n>=1&&std::abs(n-std::round(n))<1e-7,"Periods must be integer multiples of physics_dt");}req(std::abs(d("run.controller_dt")-.01)<1e-9,"Original discrete controller requires 0.01 s");
 req(d("run.duration")<=600,"Duration maximum 600 s");req(d("road.length")<=5000,"Road length maximum 5000 m");req(d("run.render_dt")>=.01,"Render period >= 10 ms");req(d("road.mu")>=.05&&d("road.mu")<=1.5,"road.mu out of range");req(std::abs(d("road.grade_percent"))<=15,"Grade must be within +/-15%");req(d("vehicle.front_axle_x")>d("vehicle.body_cg_x")&&d("vehicle.body_cg_x")>d("vehicle.rear_axle_x"),"CG must be between axles");req(d("vehicle.length")>d("vehicle.front_axle_x")-d("vehicle.rear_axle_x"),"Wheelbase exceeds length");req(d("vehicle.width")<=d("road.width"),"Road too narrow");
 req(d("scenario.lead_enabled")==0||d("scenario.lead_enabled")==1,"lead_enabled must be 0/1");req(d("scenario.profile_type")==0||d("scenario.profile_type")==1,"profile_type must be 0/1");req(d("scenario.ego_front")>=d("vehicle.length")&&d("scenario.ego_front")<d("road.length"),"Invalid ego front position");if(d("scenario.lead_enabled"))req(d("scenario.lead_front")-d("vehicle.length")>d("scenario.ego_front")&&d("scenario.lead_front")<d("road.length"),"Lead must be ahead without overlap");
 req(d("scc.rd_lower")<=d("scc.rd_upper")&&d("scc.rd_upper")<=d("scc.object_range"),"Invalid SCC ranges");req(d("scc.ax_min")<=0&&d("scc.ax_max")>=0&&d("scc.ax_min")>=-3.99,"Invalid SCC acceleration limits (AEB cap -3.99)");req(d("scc.dead_low")<=0&&d("scc.dead_high")>=0&&d("pedal.dead_low")<=0&&d("pedal.dead_high")>=0,"Invalid dead zones");req(d("pedal.output_min")>=-1&&d("pedal.output_min")<0&&d("pedal.output_max")<=1&&d("pedal.output_max")>0,"Invalid pedal bounds");req(d("pedal.filter_a")>=0&&d("pedal.filter_a")<1&&d("pedal.filter_b")>=0&&d("pedal.filter_b")<=1,"Invalid filter");
 req(d("engine.lock_ratio")>0&&d("engine.lock_ratio")<1&&d("engine.efficiency")>0&&d("engine.efficiency")<=1,"Invalid drivetrain parameter");req(d("tire.E")<=1&&d("tire.E")>=-2,"Invalid tire E");auto gears=vec("engine.gear_ratios");req(gears.size()>=2&&gears.size()<=10,"Invalid gear count");for(double g:gears)req(g>0,"Invalid gear ratio");auto shifts=tab("engine.shift_map",3);req(shifts.size()==gears.size()-1,"Shift table must have N-1 rows");for(size_t i=0;i<shifts.size();++i)req(shifts[i][0]==i+1&&shifts[i][1]<shifts[i][2],"Bad shift row");for(auto k:{"engine.full_map","engine.drag_map","engine.converter_k","engine.converter_mu"})tab(k);auto profile=tab("scenario.profile");req(profile.front()[0]==0,"Profile must begin at time 0");for(auto&r:profile){req(r[0]>=0,"Negative profile time");req(d("scenario.profile_type")==1?r[1]>=0:std::abs(r[1])<=20,"Invalid profile value");}

 req(d("scenario.lateral_mode")>=0&&d("scenario.lateral_mode")<=3&&std::floor(d("scenario.lateral_mode"))==d("scenario.lateral_mode"),"lateral_mode: 0=off, 1=steer input, 2=S-reference, 3=Road Editor Pure Pursuit");
 req(d("vehicle.yaw_inertia_kgm2")>100&&d("vehicle.yaw_inertia_kgm2")<20000,"Invalid yaw inertia");
 req(d("tire.cornering_front_nprad")>1000&&d("tire.cornering_rear_nprad")>1000,"Invalid lateral cornering stiffness");
 req(d("scc.steer_tau_s")>=.01&&d("scc.steer_tau_s")<=3,"Steering actuator time constant out of range");
 req(d("scc.steer_max_deg")>=1&&d("scc.steer_max_deg")<=45,"Steering limit out of range");
 req(d("scc.lateral_ky_radpm")>=0&&d("scc.lateral_ky_radpm")<=2&&d("scc.lateral_kpsi")>=0&&d("scc.lateral_kpsi")<=10,"Invalid lateral gains");
 req(d("road.path_wavelength_m")>=20&&d("road.path_wavelength_m")<=5000,"Path wavelength out of range");
 req(std::abs(d("scenario.steer_angle_deg"))<=45,"Steer angle too large");
 req(std::abs(d("scenario.lateral_yaw0_deg"))<=85,"Initial yaw out of range");
 req(std::abs(d("scenario.lateral_y0_m"))<=30,"Initial lateral offset out of range");
 req(std::abs(d("road.path_amplitude_m"))<=30,"Road reference amplitude out of range");
 req(d("scc.pp_lookahead_min_m")>=2&&d("scc.pp_lookahead_min_m")<=50,"Pure Pursuit lookahead minimum 2..50 m");
 req(d("scc.pp_lookahead_time_s")>=0&&d("scc.pp_lookahead_time_s")<=5,"Pure Pursuit time 0..5 s");
 if(d("scenario.lateral_mode")==3){auto it=values.find("road.file"),snapshot=values.find("road.snapshot");
  const bool hasSnapshot=snapshot!=values.end()&&!snapshot->second.empty();
  req(hasSnapshot||(it!=values.end()&&!it->second.empty()),"Road Editor path or snapshot missing");
  const auto road=hasSnapshot?RoadDocument::fromInline(snapshot->second):RoadDocument::load(it->second);req(road.length()>d("scenario.ego_front")+1,"Road GT too short for ego start");req(std::abs(road.width()-d("road.width"))<.01,"Road width and road.file width mismatch");req(std::abs(road.length()-d("road.length"))<2.,"Road length and road.file GT length mismatch");}
 if(d("scenario.lateral_mode")==2)req(std::abs(d("road.path_amplitude_m"))+.5*d("vehicle.width")+.15<=.5*d("road.width"),"Reference S-bend leaves straight rendered road; widen road.width or reduce path amplitude");
 validateGraphs(*this);
}
}
