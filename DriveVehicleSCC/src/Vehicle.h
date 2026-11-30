#pragma once
#include "Config.h"
#include <array>
#include <deque>
namespace scc {
struct Wheel {double omega=0,angle=0,slip=0,fx=0,fz=0,drive=0,brake=0;};
struct VehicleState {double s=0,v=0,a=0,rpm=0,engineTorque=0,converterTorque=0,brakePressure=0,drag=0,rolling=0,gradeForce=0;int gear=1;std::array<Wheel,4>wheels{};};
class VehicleDynamics {
 struct Params {double m,r,lf,lr,h,ifront,irear,cd,area,rho,grade,mu,crr,B,C,E,relax,low,engineI,idle,exponent,lockC,lockR,final,eta,shiftDelay,pedalForce,pressureGain,brakeDelay,brakeBuild,bf,br;Table full,drag,k,mult,shift;std::vector<double> gears;};
 Params p_{};VehicleState x_{};double engineOmega_=0,shiftTimer_=0,pressure_=0;std::deque<double> brakeQueue_;int pending_=0;
 public: void reset(const Config&);void step(double gas,double brake,double dt);const VehicleState& state()const{return x_;}
};
}
