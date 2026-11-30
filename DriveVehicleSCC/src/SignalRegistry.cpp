#include "SignalRegistry.h"
#include <limits>
namespace scc {
static double nan(){return std::numeric_limits<double>::quiet_NaN();}
const std::vector<Signal>& signalRegistry(){static const auto registry=[] {
 std::vector<Signal> v;
 auto add=[&](std::string id,std::string g,std::string n,std::string u,auto fn,bool discrete=false){v.push_back({id,g,n,u,discrete,fn});};
#define S(ID,G,N,U,EXPR) add(ID,G,N,U,[](const Sample&s,const Config&){return double(EXPR);})
#define D(ID,G,N,U,EXPR) add(ID,G,N,U,[](const Sample&s,const Config&){return double(EXPR);},true)
 S("ego.s","Ego","Ego front position","m",s.egoS); S("ego.v","Ego","Ego speed","km/h",s.egoV*3.6); S("ego.a","Ego","Actual acceleration","m/s²",s.egoA); S("ego.jerk","Ego","Jerk","m/s³",nan());
 S("lat.x","Lateral","Global X","m",s.lateral.x);S("lat.y","Lateral","Global Y","m",s.lateral.y);
 S("lat.yaw","Lateral","Yaw angle","deg",s.lateral.yaw*180/3.141592653589793);
 S("lat.vy","Lateral","Lateral velocity","m/s",s.lateral.vy);
 S("lat.r","Lateral","Yaw rate","deg/s",s.lateral.yawRate*180/3.141592653589793);
 S("lat.ay","Lateral","Lateral acceleration","m/s²",s.lateral.ay);
 S("lat.steer","Steering","Actual steering angle","deg",s.lateral.steer*180/3.141592653589793);
 S("lat.steer_cmd","Steering","Steering command","deg",s.lateral.steerCommand*180/3.141592653589793);
 S("lat.fy_f","Lateral","Front axle lateral force","N",s.lateral.fyFront);
 S("lat.fy_r","Lateral","Rear axle lateral force","N",s.lateral.fyRear);
 S("lat.alpha_f","Lateral","Front tire slip angle","deg",s.lateral.slipFront*180/3.141592653589793);
 S("lat.alpha_r","Lateral","Rear tire slip angle","deg",s.lateral.slipRear*180/3.141592653589793);
 S("lat.ref_y","Path","Reference Y","m",s.lateral.targetY);
 S("lat.gt_s","Path / GT","Projected station s","m",s.lateral.gtStation);
 S("lat.gt_x","Path / GT","GT centerline global X","m",s.lateral.targetX);
 S("lat.gt_y","Path / GT","GT centerline global Y","m",s.lateral.targetY);
 S("lat.gt_heading","Path / GT","GT heading","deg",s.lateral.targetHeading*180/3.141592653589793);
 S("lat.gt_kappa","Path / GT","GT curvature","1/m",s.lateral.gtCurvature);
 S("lat.lookahead_x","Path / GT","Lookahead global X","m",s.lateral.lookaheadX);
 S("lat.lookahead_y","Path / GT","Lookahead global Y","m",s.lateral.lookaheadY);
 S("lat.lookahead","Path / GT","Lookahead distance","m",s.lateral.lookaheadDistance);
 S("lat.ey","Path","Cross-track error (ref - ego)","m",s.lateral.trackingError);
 S("lat.epsi","Path","Heading error (ref - ego)","deg",s.lateral.headingError*180/3.141592653589793);
 S("lead.s","Lead","Lead front position","m",s.leadPresent?s.leadS:nan());S("lead.v","Lead","Lead speed","km/h",s.leadPresent?s.leadV*3.6:nan());S("lead.a","Lead","Lead acceleration","m/s²",s.leadPresent?s.leadA:nan());
 S("rel.rd","Relative","RD","m",s.leadPresent?s.rd:nan());S("rel.rv","Relative","RV (lead - ego)","m/s",s.leadPresent?s.rv:nan());S("rel.ttc","Relative","Closing TTC","s",s.leadPresent&&s.rd>0&&s.rv<0?s.rd/-s.rv:nan());D("rel.valid","Relative","Target valid","flag",s.valid);
 add("scc.vset","SCC","Set speed","km/h",[](const Sample&,const Config&c){return c.d("scc.set_speed_kmh");});
 S("scc.rdset","SCC","RD set","m",s.valid?s.scc.desiredGap:nan());S("scc.err_rd","SCC","RD error (actual - set)","m",s.valid?s.rd-s.scc.desiredGap:nan());S("scc.raw","SCC","Raw ax command","m/s²",s.scc.raw);S("scc.des","SCC","Desired acceleration","m/s²",s.scc.desired);S("scc.cruise","SCC","Cruise acceleration","m/s²",s.scc.cruise);S("scc.follow","SCC","Follow acceleration","m/s²",s.valid?s.scc.follow:nan());S("scc.krd","SCC","K_RD","gain",s.scc.krd);S("scc.krv","SCC","K_RV","gain",s.scc.krv);S("scc.ttc","SCC","Chart TTC","s",s.valid?s.scc.ttc:nan());D("scc.mode","SCC","Mode (1/2/3/4)","index",int(s.scc.mode));D("scc.aeb","SCC","AEB flag","flag",s.scc.aeb);
 S("pedal.gas","Gas / Brake","Gas","0..1",s.pedal.gas);S("pedal.brake","Gas / Brake","Brake","0..1",s.pedal.brake);S("pedal.err","Gas / Brake","Ax error (desired - actual)","m/s²",s.scc.desired-s.egoA);S("pedal.raw","Gas / Brake","PI raw","ratio",s.pedal.raw);S("pedal.sat","Gas / Brake","PI saturated","ratio",s.pedal.saturated);S("pedal.filter","Gas / Brake","Filter output","ratio",s.pedal.filtered);S("pedal.integral","Gas / Brake","PI integral","ratio",s.pedal.integral);
 S("engine.rpm","Powertrain","Engine speed","rpm",s.vehicle.rpm);S("engine.torque","Powertrain","Engine torque","Nm",s.vehicle.engineTorque);S("engine.converter","Powertrain","Converter torque","Nm",s.vehicle.converterTorque);D("engine.gear","Powertrain","Gear","index",s.vehicle.gear);S("brake.pressure","Brake","Brake pressure (model)","model unit",s.vehicle.brakePressure);
 S("force.drag","Resistance","Air drag","N",s.vehicle.drag);S("force.roll","Resistance","Rolling resistance","N",s.vehicle.rolling);S("force.grade","Resistance","Grade force","N",s.vehicle.gradeForce);
#undef S
#undef D
 for(size_t i=0;i<4;i++){std::string n=std::vector<std::string>{"FL","FR","RL","RR"}[i],g="Wheel / "+n,id="wheel."+n+".";
  auto w=[&](const char* key,const char* label,const char* unit,double Wheel::*member){add(id+key,g,n+" "+label,unit,[i,member](const Sample&s,const Config&){return s.vehicle.wheels[i].*member;});};
  w("omega","angular speed","rad/s",&Wheel::omega);w("angle","angle","rad",&Wheel::angle);w("slip","slip ratio","ratio",&Wheel::slip);w("fx","longitudinal force","N",&Wheel::fx);w("fz","vertical load","N",&Wheel::fz);w("drive","drive torque","Nm",&Wheel::drive);w("brake","brake torque","Nm",&Wheel::brake);
 }
 // Reference curves read from each run's immutable applied config, not the GUI editor.
 auto param=[&](const char* key,const char* group,const char* label,const char* unit){std::string k(key);add("cfg."+k,group,label,unit,[k](const Sample&,const Config&c){return c.d(k);});};
 param("scc.safety_gap","Config / SCC","Safety gap (config)","m");param("scc.time_gap","Config / SCC","Time gap (config)","s");
 param("scc.krd","Config / SCC","K_RD base (config)","gain");param("scc.krv","Config / SCC","K_RV base (config)","gain");
 param("scc.rd_lower","Config / SCC","Follow entry range","m");param("scc.rd_upper","Config / SCC","Follow exit range","m");param("scc.object_range","Config / SCC","Object range","m");param("scc.ttc_threshold","Config / SCC","TTC threshold","s");
 param("scc.ax_min","Config / SCC","Ax lower limit","m/s²");param("scc.ax_max","Config / SCC","Ax upper limit","m/s²");param("scc.stop_ax","Config / SCC","Stop ax (raw)","m/s²");param("scc.aeb_ax","Config / SCC","AEB ax (raw)","m/s²");
 param("pedal.kp","Config / Gas-Brake","Pedal Kp (config)","gain");param("pedal.ki","Config / Gas-Brake","Pedal Ki (config)","gain");param("pedal.aw","Config / Gas-Brake","Anti-windup (config)","gain");
 param("pedal.dead_low","Config / Gas-Brake","Pedal dead zone low","ratio");param("pedal.dead_high","Config / Gas-Brake","Pedal dead zone high","ratio");
 param("road.mu","Config / Vehicle & road","Road friction (config)","ratio");param("road.grade_percent","Config / Vehicle & road","Road grade (config)","%");param("tire.radius","Config / Vehicle & road","Rolling radius (config)","m");
 add("cfg.vehicle.mass","Config / Vehicle & road","Total vehicle mass (derived)","kg",[](const Sample&,const Config&c){return c.mass();});
 return v;}();return registry;}
const Signal* signal(const std::string&id){for(const auto&s:signalRegistry())if(s.id==id)return &s;return nullptr;}
double signalValue(const Signal&s,const std::vector<Sample>& data,size_t i,const Config& c){if(i>=data.size())return nan();if(s.id=="ego.jerk"){if(i==0||data[i].t<=data[i-1].t)return nan();return (data[i].egoA-data[i-1].egoA)/(data[i].t-data[i-1].t);}return s.value(data[i],c);}
RangeStats signalStats(const Signal&s,const std::vector<Sample>& data,const Config&c,double a,double b){RangeStats r;double sum=0,sq=0;for(size_t i=0;i<data.size();++i){if(data[i].t<a||data[i].t>b)continue;double y=signalValue(s,data,i,c);if(!std::isfinite(y))continue;if(!r.count)r.min=r.max=y;else{r.min=std::min(r.min,y);r.max=std::max(r.max,y);}++r.count;sum+=y;sq+=y*y;}if(r.count){r.mean=sum/r.count;r.rms=std::sqrt(sq/r.count);}return r;}
}
