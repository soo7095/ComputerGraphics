#include "Vehicle.h"
#include <numeric>
namespace scc {
constexpr double g=9.81,pi=3.14159265358979323846;
void VehicleDynamics::reset(const Config& c){auto v=[&](const char*k){return c.d(std::string("vehicle.")+k);};auto e=[&](const char*k){return c.d(std::string("engine.")+k);};auto b=[&](const char*k){return c.d(std::string("brake.")+k);};auto t=[&](const char*k){return c.d(std::string("tire.")+k);};
 p_={};auto&p=p_;p.m=c.mass();p.r=t("radius");double mf=2*(v("carrier_front_mass")+v("wheel_front_mass")),mr=2*(v("carrier_rear_mass")+v("wheel_rear_mass"));double cg=((v("body_mass")+v("extra_mass"))*v("body_cg_x")+mf*v("front_axle_x")+mr*v("rear_axle_x"))/p.m;
 p.lf=v("front_axle_x")-cg;p.lr=cg-v("rear_axle_x");p.h=((v("body_mass")+v("extra_mass"))*v("body_cg_z")+(mf+mr)*v("axle_z"))/p.m;p.ifront=v("wheel_inertia_front");p.irear=v("wheel_inertia_rear");p.cd=v("cd");p.area=v("area");p.rho=v("air_density");p.grade=std::atan(c.d("road.grade_percent")/100);p.mu=c.d("road.mu");p.crr=t("rolling_factor");p.B=t("B");p.C=t("C");p.E=t("E");p.relax=t("relax_length");p.low=t("low_speed");p.engineI=e("inertia");p.idle=e("idle_rpm");p.exponent=e("exponent");p.lockC=e("lock_coupling");p.lockR=e("lock_ratio");p.final=e("final_ratio");p.eta=e("efficiency");p.shiftDelay=e("shift_delay");p.pedalForce=b("pedal_force");p.pressureGain=b("pressure_gain");p.brakeDelay=b("response_delay");p.brakeBuild=b("build_time");p.bf=b("front_gain");p.br=b("rear_gain");p.full=c.tab("engine.full_map");p.drag=c.tab("engine.drag_map");p.k=c.tab("engine.converter_k");p.mult=c.tab("engine.converter_mu");p.shift=c.tab("engine.shift_map",3);p.gears=c.vec("engine.gear_ratios");
 x_={};x_.s=c.d("scenario.ego_front");x_.v=c.d("scenario.ego_speed_kmh")/3.6;for(auto&w:x_.wheels)w.omega=x_.v/p.r; x_.gear=1;while(x_.gear<int(p.gears.size())&&x_.v/p.r*p.gears[x_.gear-1]*p.final*60/(2*pi)>p.shift[x_.gear-1][2])++x_.gear;
 engineOmega_=std::max(p.idle*2*pi/60,x_.v/p.r*p.gears[x_.gear-1]*p.final);x_.rpm=engineOmega_*60/(2*pi);pressure_=shiftTimer_=0;pending_=0;brakeQueue_.assign(size_t(std::llround(p.brakeDelay/c.d("run.physics_dt"))),0);double normal=p.m*g*std::cos(p.grade);for(int i=0;i<4;++i)x_.wheels[i].fz=normal*(i<2?p.lr:p.lf)/(2*(p.lf+p.lr));}
void VehicleDynamics::step(double gas,double brake,double dt){auto&p=p_;auto&x=x_;gas=clamp(gas,0,1);brake=clamp(brake,0,1);
 // Pedal -> pressure with transport delay and first-order buildup (interpretation of Hyd settings).
 double delayed=brake;if(!brakeQueue_.empty()){delayed=brakeQueue_.front();brakeQueue_.pop_front();brakeQueue_.push_back(brake);}pressure_+=(delayed*p.pedalForce*p.pressureGain-pressure_)*(1-std::exp(-dt/p.brakeBuild));x.brakePressure=pressure_;
 double avg=(x.wheels[0].omega+x.wheels[1].omega)*.5;double ratio=p.gears[x.gear-1]*p.final;double turbine=std::max(0.0,avg*ratio);double trpm=turbine*60/(2*pi);
 if(pending_){shiftTimer_-=dt;if(shiftTimer_<=0){x.gear=pending_;pending_=0;ratio=p.gears[x.gear-1]*p.final;turbine=std::max(0.0,avg*ratio);}}
 else{int newGear=x.gear;if(x.gear<int(p.gears.size())&&trpm>p.shift[x.gear-1][2])++newGear;else if(x.gear>1&&trpm<p.shift[x.gear-2][1])--newGear;if(newGear!=x.gear){pending_=newGear;shiftTimer_=p.shiftDelay;}}
 x.rpm=engineOmega_*60/(2*pi);double full=lookup(p.full,x.rpm),drag=lookup(p.drag,x.rpm);x.engineTorque=drag+std::pow(gas,p.exponent)*(full-drag);
 // Hydraulic converter approximate law T_p=(k_E*n)^2. Near coupling speed use bounded elastic/viscous torque to support overrun.
 double sr=turbine/std::max(1.0,engineOmega_);double pump=std::pow(lookup(p.k,clamp(sr,0,1))*x.rpm,2),trans=pump*lookup(p.mult,clamp(sr,0,1));
 double coupling=clamp(p.lockC*(engineOmega_-turbine),-350.0,350.0);
 // Avoid a discontinuous converter-mode blend; unlocked overrun is approximated by viscous backdrive.
 if(sr>1.0){pump=coupling;trans=coupling;}
 // Approximate lock-up only in high turbine-speed operation; actual TCU lock-up control is not reproduced.
 double lock=clamp((trpm-2500.0)/1000.0,0.0,1.0)*clamp((sr-p.lockR)/(1-p.lockR),0.0,1.0);
 pump=(1-lock)*pump+lock*coupling;trans=(1-lock)*trans+lock*coupling;
 if(pending_) {pump*=.65;trans*=.65;} // approximate torque reduction while shifting
 double idleOmega=p.idle*2*pi/60;double idleTorque=clamp((idleOmega-engineOmega_)*3.0,0.0,std::max(0.0,full));engineOmega_=clamp(engineOmega_+dt*(x.engineTorque+idleTorque-pump)/p.engineI,idleOmega*.85,p.full.back()[0]*2*pi/60);x.rpm=engineOmega_*60/(2*pi);x.converterTorque=trans;
 double drive=trans*ratio*p.eta/2;double normal=p.m*g*std::cos(p.grade);double front=clamp((normal*p.lr-p.m*(x.a+g*std::sin(p.grade))*p.h)/(p.lf+p.lr),0,normal);double total=0;
 x.drag=.5*p.rho*p.cd*p.area*x.v*x.v;x.gradeForce=p.m*g*std::sin(p.grade);x.rolling=p.crr*normal*clamp(x.v/.2,0,1);
 for(int i=0;i<4;++i){auto&w=x.wheels[i];w.fz=(i<2?front:normal-front)/2;w.drive=i<2?drive:0;w.brake=pressure_*(i<2?p.bf:p.br);double I=i<2?p.ifront:p.irear;
 // Smooth slip at low speed, tire relaxation; semi-implicit local wheel-force update with fixed point bisection.
 double old=w.omega,oldFx=w.fx;double denom=std::max({p.low,x.v,std::abs(old*p.r)});double alpha=1-std::exp(-dt*std::max(x.v,p.low)/p.relax);
 auto force=[&](double om){double k=(p.r*om-x.v)/denom,bk=p.B*k;double target=p.mu*w.fz*std::sin(p.C*std::atan(bk-p.E*(bk-std::atan(bk))));return oldFx+alpha*(target-oldFx);};
 // Brake opposes rotation and cannot reverse wheel. Solve within conservative torque bounds.
 auto residual=[&](double om){return om-old-dt/I*(w.drive-w.brake-p.r*force(om));};
 double lo=0,hi=std::max(0.0,old+dt/I*(std::abs(w.drive)+w.brake+p.r*p.mu*w.fz))+1;
 if(residual(0)>=0)w.omega=0;else{for(int j=0;j<24;++j){double mid=(lo+hi)/2;if(residual(mid)>0)hi=mid;else lo=mid;}w.omega=(lo+hi)/2;}
 // Unilateral wheel rotation (forward-only scope). Actual held brake torque is not separately logged.
 w.slip=(p.r*w.omega-x.v)/denom;w.fx=force(w.omega);w.angle=std::fmod(w.angle+w.omega*dt,2*pi);total+=w.fx;
 }
 double a=(total-x.drag-x.rolling-x.gradeForce)/p.m;double oldV=x.v;x.v=std::max(0.0,oldV+a*dt);x.a=(x.v-oldV)/dt;x.s+=(oldV+x.v)*.5*dt;
}
}
