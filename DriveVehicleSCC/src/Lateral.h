#pragma once
#include "Config.h"
#include "RoadGeometry.h"
namespace scc {
// All poses are in a right-handed, road-horizontal frame: +X forward, +Y left,
// yaw > 0 left (counterclockwise). The VTK visualization maps X to world -X.
struct RoadReference {double y=0,heading=0,curvature=0;};
RoadReference roadReference(const Config&,double station);
struct LateralState {
 double x=0,y=0,yaw=0,vy=0,yawRate=0,ay=0,steer=0,steerCommand=0;
 double fyFront=0,fyRear=0,slipFront=0,slipRear=0;
 double targetY=0,targetHeading=0,trackingError=0,headingError=0;
 double targetX=0,gtStation=0,gtCurvature=0,lookaheadX=0,lookaheadY=0,lookaheadDistance=0;
};
class LateralDynamics {
 Config c_;LateralState x_{};RoadDocument road_;
 double mass_=1400,Iz_=2200,lf_=1,lr_=1,Cf_=70000,Cr_=70000,mu_=1,tau_=0.15,maxSteer_=0.45;
 int mode_=0;
 void reference();
public:
 void reset(const Config&);
 void controllerStep(double vx);
 void step(double vx,double dt,double longitudinalS);
 const LateralState& state()const{return x_;}
};
}
