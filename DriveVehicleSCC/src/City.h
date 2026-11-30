#pragma once
#include "Config.h"
#include <array>
#include <cstddef>
#include <istream>
#include <ostream>
#include <string>
#include <vector>
namespace scc {
// SI coordinates +X east, +Y north, +Z up. Ego front bumper follows y=0.
struct CityObject {std::string asset; double x=0,y=0,z=0,yaw=0,sx=1,sy=1,sz=1;};
struct CityLayout {
 std::array<double,3> x{{60,150,240}};
 std::array<double,3> y{{-68.25,1.75,71.75}};
 void validate()const;
};
struct CityDocument {
 CityLayout layout;
 int trafficCount=18; double targetKmh=36; std::vector<CityObject> objects;
 static CityDocument defaults(CityLayout layout={}); static const std::vector<std::string>& assets();
 void validate() const; void write(std::ostream&) const; static CityDocument read(std::istream&);
};
Config cityConfig(Config c);
struct CityPose {double x=0,y=0,yaw=0;};
struct CityVehicle {CityPose pose; double speed=0,accel=0; int id=0; double distance=0,steer=0;};
struct CitySnapshot {std::vector<CityVehicle> cars; double t=0;};
struct CityLead {bool present=false; double front=0,gap=1e6,speed=0,accel=0;};
struct CityJunction {double x,y;};
struct CityRoute {
 struct Gate {double station; int junction; bool horizontal;};
 std::vector<CityPose> points; std::vector<double> stations; std::vector<Gate> gates; bool loop=false;
 double length() const{return stations.back();} CityPose sample(double s)const;
};
class CityTraffic {
 struct Car {int id,route; double s,v,a=0,distance=0;};
 CityDocument doc_; std::vector<Car> cars_; std::vector<CityRoute> routes_;
 double time_=0; double egoLength_=4.205;
 static double distanceAhead(const CityRoute&,double from,double to);
 double gapTo(const Car&, const CityPose&,double length,double* projected=nullptr)const;
 bool blocked(const CityRoute::Gate&,int id,double egoFront)const;
public:
 static constexpr double laneWidth=3.5, roadCenter=1.75, carLength=4.2, roadLength=300;
 static std::array<CityJunction,9> junctions(const CityLayout& layout={});
 static bool green(int junction,bool horizontal,double t);
 static bool yellow(int junction,bool horizontal,double t);
 static std::vector<CityRoute> network(const CityLayout& layout={});
 static double idm(double v,double target,double gap,double leaderV);
 explicit CityTraffic(const CityDocument&,double egoFront,double egoLength);
 void step(double dt,double egoFront,double egoSpeed);
 CitySnapshot snapshot() const;
 CityLead lead(double egoFront) const;
 double signalGap(double egoFront)const;
 const std::vector<CityRoute>& routes()const{return routes_;}
};
}
