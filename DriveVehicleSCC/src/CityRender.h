#pragma once
#include "City.h"
#include <vtkSmartPointer.h>
#include <array>
#include <map>
#include <vector>
class vtkActor;class vtkRenderer;
namespace scc {
class CityRender {
 struct CarActors {vtkSmartPointer<vtkActor> body,cabin,brake;std::array<vtkSmartPointer<vtkActor>,4> wheels;};
 struct CarlaCarActors {
  std::vector<vtkSmartPointer<vtkActor>> body;
  std::array<vtkSmartPointer<vtkActor>,4> wheels;
  vtkSmartPointer<vtkActor> brake;
  std::array<std::array<double,3>,4> pivots;
  double front=0,ground=0,radius=0,scale=1;
 };
 std::vector<vtkSmartPointer<vtkActor>> staticActors_;
 std::vector<CarActors> cars_;
 std::map<int,CarlaCarActors> carlaCars_;
 std::array<std::array<std::array<vtkSmartPointer<vtkActor>,3>,2>,9> signals_;
public:
 struct TeslaEgoPart {
  vtkSmartPointer<vtkActor> actor;
  double x=0,y=0,z=0;
  int wheel=-1;
  bool brake=false,paint=false;
 };
 static std::vector<TeslaEgoPart> buildTeslaEgo(const Config&,bool textures,bool pbr);
 void build(vtkRenderer*,vtkRenderer*,const CityDocument&,bool textures,bool pbr,int detail=1,bool skyline=true);
 void update(const CitySnapshot&);
};
}
