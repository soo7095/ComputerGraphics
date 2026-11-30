#include "CityEditing.h"
#include <sstream>
#include <cmath>
#include <algorithm>
namespace scc {
CityObject editTransform(const CityObject& base,EditMode mode,int axis,double delta,double snap){
 if(!std::isfinite(delta)||!std::isfinite(snap)||snap<0||axis<0||axis>3)throw std::invalid_argument("Invalid edit transform");
 auto o=base;auto quant=[&](double x){return snap>0?std::round(x/snap)*snap:x;};
 if(mode==EditMode::Move){if(axis>2)throw std::invalid_argument("Move axis");double* p[]={&o.x,&o.y,&o.z};double bound=axis==2?100:1000;*p[axis]=std::clamp(quant(*p[axis]+delta),-bound,bound);}
 else if(mode==EditMode::Rotate){if(axis!=2)throw std::invalid_argument("Yaw only");o.yaw=std::remainder(quant(o.yaw+delta),360.);}
 else{double* p[]={&o.sx,&o.sy,&o.sz};for(int i=0;i<3;++i)if(axis==3||axis==i)*p[i]=std::clamp(quant(*p[i]*std::exp(std::clamp(delta,-8.,8.))),.05,20.);}
 return o;
}
std::string assetCategory(const std::string&a){if(a.rfind("Building_",0)==0||a.rfind("City_",0)==0)return "Buildings";if(a.rfind("Sidewalk_",0)==0||a=="Plaza"||a=="Parking_Lot")return "Road & paving";if(a=="Tree"||a.rfind("Tree_",0)==0||a=="Park_Fountain"||a=="Park_Playground")return "Parks & vegetation";if(a.rfind("Parked_",0)==0)return "Parked vehicles";return "Street furniture";}
CityDocument districtCity(CityLayout layout){auto d=CityDocument::defaults(layout);double xPark=(layout.x[0]+layout.x[1])/2,yPark=(layout.y[0]+layout.y[1])/2-1.75;double xParking=(layout.x[1]+layout.x[2])/2,yParking=(layout.y[1]+layout.y[2])/2+1.25;
 // Reserve entire blocks for parks and parking; remove all paved plots/buildings in those blocks.
 auto within=[&](const CityObject&o,double x0,double x1,double y0,double y1){return o.x>x0+10&&o.x<x1-10&&o.y>y0+10&&o.y<y1-10;};
 d.objects.erase(std::remove_if(d.objects.begin(),d.objects.end(),[&](auto&o){return within(o,layout.x[0],layout.x[1],layout.y[0],layout.y[1])||within(o,layout.x[1],layout.x[2],layout.y[1],layout.y[2]);}),d.objects.end());
 d.objects.push_back({"Park_Fountain",xPark,yPark,.03,0,1,1,1});d.objects.push_back({"Park_Playground",xPark-8,yPark+9,.05,0,1,1,1});
 for(double dx:{-11.,11.})for(double dy:{-10.,10.})d.objects.push_back({"Tree",xPark+dx,yPark+dy});
 d.objects.push_back({"Parking_Lot",xParking,yParking,.03,0,1,1,1});
 for(int i=0;i<5;++i)d.objects.push_back({i==2?"Parked_Van":"Parked_Sedan",xParking-6+3*i,yParking+3,.08,90});
 d.objects.push_back({"Parked_Bus",xParking-5,yParking-4,.08,0});d.objects.push_back({"Parked_Truck",xParking+7,yParking-4,.08,0});d.validate();return d;
}
CityDocument carlaDistrictCity(CityLayout layout){
 auto d=districtCity(layout);
 const double center=layout.y[1];
 auto nearJunction=[&](double x,double buffer){
  return std::any_of(layout.x.begin(),layout.x.end(),[&](double j){return std::abs(j-x)<buffer;});
 };
 auto& objects=d.objects;
 for(auto& object:objects)if(object.asset=="Parked_Bus")object.asset="Parked_CarlaFuso";
 objects.erase(std::remove_if(objects.begin(),objects.end(),[&](const CityObject& o){
  if(o.x<25||o.x>125||std::abs(o.y-center)>33)return false;
  return o.asset.rfind("Building_",0)==0||o.asset.rfind("City_",0)==0||
         o.asset=="Lamp"||o.asset=="Tree"||o.asset=="Sidewalk_Straight_3m";
 }),objects.end());
 for(int side:{-1,1}){
  std::vector<std::pair<double,double>> runs;
  double start=25;
  for(double j:layout.x){
   if(j+8<=start||j-8>=125)continue;
   if(j-8>start)runs.emplace_back(start,j-8);
   start=j+8;
  }
  if(start<125)runs.emplace_back(start,125);
  for(const auto& [from,to]:runs)for(double segment=from;segment<to;segment+=45.){
   const double end=std::min(segment+45.,to);
   if(end-segment>=.15)
    objects.push_back({"Sidewalk_Straight_3m",(segment+end)*.5,center+side*5.,0,
                       side==1?180.:0.,(end-segment)/3.,1.,1.});
  }
  for(double x=32;x<=120;x+=12){
   if(nearJunction(x,12))continue;
   objects.push_back({side==1?"Building_CarlaHotel":"Building_CarlaBlock",x,
                      center+side*19.,.04,side==1?0.:90.,
                      side==1?1.30:.56,side==1?2.5:1.,side==1?2.1:1.6});
   objects.push_back({"Tree_CarlaPalm",x,center+side*8.4,.02,x*3,.7,.7,1.});
   if(static_cast<int>(x)%24==8){
    objects.push_back({"Prop_CarlaLamp",x,center+side*5.1,.14,0,.55,.55,.55});
    objects.push_back({"Prop_CarlaBench",x+3.,center+side*5.3,.14,side==1?180.:0.});
   }
  }
 }
 for(double j:layout.x)if(j>=25&&j<=125){
  objects.push_back({"Prop_CarlaSign",j-8.2,center-4.6,.13,0});
  objects.push_back({"Prop_Drain",j+9.,center-3.42,.019,0});
 }
 d.validate();
 return d;
}
CityDocument carlaExpandedCity(CityLayout layout){
 auto d=carlaDistrictCity(layout);
 size_t buildings=0,trees=0,lamps=0;
 for(auto& object:d.objects){
  if(object.asset=="City_Office"||object.asset=="City_Apartments"||object.asset=="City_Shops"){
   if(buildings++%2!=0)continue;
   if(object.asset=="City_Apartments"){
    object.asset="Building_CarlaBlock";
    object.sy*=.49;
    object.sz*=1.7;
   }else{
    object.asset="Building_CarlaHotel";
    object.sy*=2.5;
    object.sz*=1.6;
   }
  }else if(object.asset=="Tree"){
   if(trees++%3!=0)continue;
   object.asset="Tree_CarlaPalm";
   object.sx*=.65;object.sy*=.65;
  }else if(object.asset=="Lamp"){
   if(lamps++%2!=0)continue;
   object.asset="Prop_CarlaLamp";
   object.sx=.5;object.sy=.5;object.sz=.5;
  }
 }
 d.validate();
 return d;
}
static std::string key(const CityDocument& d){std::ostringstream s;d.write(s);return s.str();}
CityEditHistory::CityEditHistory(const CityDocument& d):states_{d}{d.validate();}
bool CityEditHistory::commit(const CityDocument& d){if(key(d)==key(current()))return false;states_.resize(cursor_+1);states_.push_back(d);++cursor_;if(states_.size()>64){states_.erase(states_.begin());--cursor_;}return true;}
const CityDocument& CityEditHistory::undo(){if(canUndo())--cursor_;return current();}
const CityDocument& CityEditHistory::redo(){if(canRedo())++cursor_;return current();}
}
