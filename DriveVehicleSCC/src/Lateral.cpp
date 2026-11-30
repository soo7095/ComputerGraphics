#include "Lateral.h"
#include <cmath>
#include <algorithm>
namespace scc {
namespace {constexpr double pi=3.14159265358979323846;constexpr double g=9.81;
double angleWrap(double a){return std::remainder(a,2*pi);}}
RoadReference roadReference(const Config&c,double station){
 // A smooth periodic S-bend, with zero initial tangent. The road itself remains
 // straight in v0.10; this is a *reference trajectory*, not a curved road mesh.
 const double a=c.d("road.path_amplitude_m"),len=c.d("road.path_wavelength_m");
 if(a==0)return {};
 const double w=2*pi/len,phase=w*station;
 const double y=.5*a*(1-std::cos(phase));
 const double dy=.5*a*w*std::sin(phase);
 const double ddy=.5*a*w*w*std::cos(phase);
 return {y,std::atan(dy),ddy/std::pow(1+dy*dy,1.5)};
}
void LateralDynamics::reference(){
 if(mode_==3){
  auto proj=road_.project(x_.x,x_.y);
  x_.gtStation=proj.s;x_.gtCurvature=proj.curvature;
  x_.targetX=proj.x;x_.targetY=proj.y;x_.targetHeading=proj.heading;
  x_.trackingError=-proj.crossTrack;x_.headingError=angleWrap(proj.heading-x_.yaw);
  return;
 }
 const auto ref=roadReference(c_,x_.x);
 x_.targetY=ref.y;x_.targetHeading=ref.heading;
 x_.trackingError=ref.y-x_.y;
 x_.headingError=angleWrap(ref.heading-x_.yaw);
}
void LateralDynamics::reset(const Config&c){
 c_=c;x_={};mode_=int(c.d("scenario.lateral_mode"));
 mass_=c.mass();Iz_=c.d("vehicle.yaw_inertia_kgm2");
 double mf=2*(c.d("vehicle.carrier_front_mass")+c.d("vehicle.wheel_front_mass"));
 double mr=2*(c.d("vehicle.carrier_rear_mass")+c.d("vehicle.wheel_rear_mass"));
 const double cg=((c.d("vehicle.body_mass")+c.d("vehicle.extra_mass"))*c.d("vehicle.body_cg_x")
     +mf*c.d("vehicle.front_axle_x")+mr*c.d("vehicle.rear_axle_x"))/mass_;
 lf_=c.d("vehicle.front_axle_x")-cg;lr_=cg-c.d("vehicle.rear_axle_x");
 Cf_=c.d("tire.cornering_front_nprad");Cr_=c.d("tire.cornering_rear_nprad");
 mu_=c.d("road.mu");tau_=c.d("scc.steer_tau_s");maxSteer_=c.d("scc.steer_max_deg")*pi/180;
 x_.x=c.d("scenario.ego_front");
 if(mode_){x_.y=c.d("scenario.lateral_y0_m");x_.yaw=c.d("scenario.lateral_yaw0_deg")*pi/180;}
 if(mode_==3){
  const auto it=c.values.find("road.file"),snapshot=c.values.find("road.snapshot");
  if(snapshot!=c.values.end()&&!snapshot->second.empty())road_=RoadDocument::fromInline(snapshot->second);
  else if(it!=c.values.end()&&!it->second.empty())road_=RoadDocument::load(it->second);
  else throw std::runtime_error("Missing road reference");
  auto p=road_.sample(c.d("scenario.ego_front"));
  double dy=c.d("scenario.lateral_y0_m");
  x_.x=p.x-dy*std::sin(p.heading);x_.y=p.y+dy*std::cos(p.heading);
  x_.yaw=angleWrap(p.heading+c.d("scenario.lateral_yaw0_deg")*pi/180);
 }
 reference();
}
void LateralDynamics::controllerStep(double vx){
 if(mode_==0){x_.steerCommand=0;return;}
 if(mode_==1){x_.steerCommand=clamp(c_.d("scenario.steer_angle_deg")*pi/180,-maxSteer_,maxSteer_);return;}
 if(mode_==3){
  reference();
  double L=std::max(c_.d("scc.pp_lookahead_min_m"),vx*c_.d("scc.pp_lookahead_time_s"));
  auto gt=road_.sample(x_.gtStation+L);
  double dx=gt.x-x_.x,dy=gt.y-x_.y;
  double actualL=std::max(.25,std::hypot(dx,dy));
  double alpha=angleWrap(std::atan2(dy,dx)-x_.yaw);
  double command=std::atan2(2*(lf_+lr_)*std::sin(alpha),actualL);
  x_.lookaheadX=gt.x;x_.lookaheadY=gt.y;x_.lookaheadDistance=L;
  x_.steerCommand=clamp(command,-maxSteer_,maxSteer_);
  return;
 }
 reference();
 const auto ref=roadReference(c_,x_.x);
 const double ff=std::atan((lf_+lr_)*ref.curvature);
 const double yGain=c_.d("scc.lateral_ky_radpm"), psiGain=c_.d("scc.lateral_kpsi");
 // Reduce steering demand at zero speed without changing sign.
 const double cmd=ff+yGain*x_.trackingError+psiGain*x_.headingError;
 x_.steerCommand=clamp(cmd,-maxSteer_,maxSteer_);
 (void)vx;
}
void LateralDynamics::step(double vx,double dt,double longitudinalS){
 if(mode_==0){x_.x=longitudinalS;reference();return;}
 const double alpha=1-std::exp(-dt/tau_);
 x_.steer+=alpha*(x_.steerCommand-x_.steer);
 x_.steer=clamp(x_.steer,-maxSteer_,maxSteer_);
 const double v=std::max(0.,vx),vSafe=std::max(1.5,v);
 const double alphaF=x_.steer-std::atan2(x_.vy+lf_*x_.yawRate,vSafe);
 const double alphaR=-std::atan2(x_.vy-lr_*x_.yawRate,vSafe);
 const double Fzf=mass_*g*lr_/(lf_+lr_),Fzr=mass_*g*lf_/(lf_+lr_);
 const double fyf=clamp(Cf_*alphaF,-mu_*Fzf,mu_*Fzf);
 const double fyr=clamp(Cr_*alphaR,-mu_*Fzr,mu_*Fzr);
 x_.slipFront=alphaF;x_.slipRear=alphaR;
 x_.fyFront=fyf;x_.fyRear=fyr;
 const double rdot=(lf_*fyf-lr_*fyr)/Iz_;
 const double vydot=(fyf+fyr)/mass_-v*x_.yawRate;
 // Below ~2m/s blend to a kinematic bicycle model to avoid tire-slip singularities.
 const double blend=clamp((v-.5)/1.5,0.,1.);
 const double rK=v*std::tan(x_.steer)/(lf_+lr_);
 x_.yawRate=blend*(x_.yawRate+rdot*dt)+(1-blend)*rK;
 x_.vy=blend*(x_.vy+vydot*dt);
 x_.ay=blend*(fyf+fyr)/mass_+(1-blend)*v*rK;
 x_.yaw=angleWrap(x_.yaw+x_.yawRate*dt);
 x_.x+=(v*std::cos(x_.yaw)-x_.vy*std::sin(x_.yaw))*dt;
 x_.y+=(v*std::sin(x_.yaw)+x_.vy*std::cos(x_.yaw))*dt;
 reference();
}
}
