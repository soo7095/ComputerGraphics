#include "CityEditing.h"
#include <iostream>
#include <sstream>
#include <cmath>
using namespace scc;
void check(bool b,const char*m){if(!b)throw std::runtime_error(m);}
void checkCarlaLayouts(){
 for(double dx:{-10.,0.,10.}){
  CityLayout layout;
  for(auto& x:layout.x)x+=dx;
  const auto corridor=carlaDistrictCity(layout);
  const auto expanded=carlaExpandedCity(layout);
  auto count=[](const CityDocument& document,const std::string& id){
   return std::count_if(document.objects.begin(),document.objects.end(),
                        [&](const auto& object){return object.asset==id;});
  };
  check(count(corridor,"Building_CarlaHotel")>0&&count(corridor,"Tree_CarlaPalm")>0,
        "corridor imported assets");
  check(count(expanded,"Building_CarlaHotel")>count(corridor,"Building_CarlaHotel"),
        "expanded city places imported buildings outside corridor");
  std::stringstream saved;
  expanded.write(saved);
  auto loaded=CityDocument::read(saved);
  check(loaded.layout.x==layout.x&&loaded.layout.y==layout.y,
        "CARLA presentation retains configured road grid");
  check(loaded.objects.size()==expanded.objects.size(),"CARLA city roundtrip");
 }
}
int main(){try{checkCarlaLayouts();auto a=CityDocument::defaults();CityEditHistory h(a);auto d=a;auto o=d.objects[0];auto x=editTransform(o,EditMode::Move,0,3.12,.5);check(std::abs(x.x-o.x-3)<1e-9,"snap X");auto y=editTransform(x,EditMode::Move,1,-2);check(y.y==x.y-2&&y.x==x.x,"Y independent");auto z=editTransform(y,EditMode::Move,2,1000);check(z.z==100,"Z clamp");auto yaw=editTransform(z,EditMode::Rotate,2,43,15);check(yaw.yaw==45,"yaw snap");auto scale=editTransform(yaw,EditMode::Scale,3,std::log(2.));check(scale.sx==std::min(20.,o.sx*2)&&scale.sy==std::min(20.,o.sy*2)&&scale.sz==2,"uniform scale clamp");d.objects[0]=scale;check(h.commit(d)&&h.canUndo()&&!h.canRedo(),"commit");check(!h.commit(d),"no-op");check(h.undo().objects[0].x==o.x&&h.canRedo(),"undo");check(h.redo().objects[0].x==x.x,"redo");h.undo();d=a;d.objects.pop_back();h.commit(d);check(!h.canRedo(),"branch clears redo");for(int i=0;i<80;++i){d.targetKmh=5+(i%50);h.commit(d);}int n=0;while(h.canUndo()){h.undo();++n;}check(n==63,"bounded history");auto district=districtCity();district.validate();for(auto name:{"Park_Fountain","Parking_Lot","Parked_Bus","Parked_Truck"})check(std::any_of(district.objects.begin(),district.objects.end(),[&](auto&o){return o.asset==name;}),"district asset");std::stringstream s;district.write(s);auto restored=CityDocument::read(s);check(restored.objects.size()==district.objects.size(),"district roundtrip");CityTraffic traffic(restored,10,4.205);for(int i=0;i<3000;++i)traffic.step(.02,10,0);check(traffic.snapshot().cars.size()==18,"district 60s traffic");std::cout<<"Editor transforms, undo/redo, district roundtrip and traffic passed; "<<district.objects.size()<<" objects\n";return 0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
