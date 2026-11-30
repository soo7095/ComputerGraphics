#pragma once
#include "Simulation.h"
#include "World.h"
#include "RoadGeometry.h"
#include <vtkSmartPointer.h>
#include <QString>
#include <QColor>
#include <vector>
#include <array>
#include <functional>
#include <memory>
class QVTKOpenGLNativeWidget; class vtkActor; class vtkRenderer; class vtkGenericOpenGLRenderWindow; class vtkBillboardTextActor3D; class vtkTextActor; class vtkCallbackCommand;
namespace scc {
struct GraphicsOptions {
 QString egoObj,leadObj; bool texture=true,pbr=true,shadows=false,environment=true,forces=false,slipColors=false,sccInfo=true,fxaa=false,citySky=true,cityIBL=false,citySSAO=false,cityShadows=false,cityTone=false; int camera=0,representation=0,cityDetail=1,cityLightMode=0,citySkyMode=0; bool citySkyline=true; double citySun=1.45,cityAmbient=.32,cityExposure=0.,cityFill=.12; bool bodyEdges=false; double bodyMetallic=.36,bodyRoughness=.34,bodyOpacity=1.,keyLight=1.,lightAzimuth=-45.,citySunElevation=45.;
 static GraphicsOptions load(); void save()const;
 QColor egoPaint;
 double egoPaintMetallic=-1.,egoPaintRoughness=-1.;
};
class CityRender;
class Scene {
 struct Part {vtkSmartPointer<vtkActor> actor;double x,y,z;int wheel=-1;bool brakeLamp=false;bool painted=false;bool rubber=false;bool reverseSpin=false;};
 QVTKOpenGLNativeWidget* widget_;
 vtkSmartPointer<vtkGenericOpenGLRenderWindow> window_;
 vtkSmartPointer<vtkRenderer> main_,front_;
 std::vector<Part> ego_,lead_;
 std::vector<vtkSmartPointer<vtkActor>> road_;
 std::array<vtkSmartPointer<vtkActor>,4> fx_,fz_;
 std::array<std::array<double,3>,4> wheelPos_{};
 vtkSmartPointer<vtkActor> gapLine_,desiredGap_,targetBox_,cg_,velocity_,accel_;
 vtkSmartPointer<vtkActor> lookaheadMarker_,projectionMarker_;
 vtkSmartPointer<vtkBillboardTextActor3D> gapText_,targetText_;
 vtkSmartPointer<vtkTextActor> hud_,pickText_;
 vtkSmartPointer<vtkCallbackCommand> pickerCallback_;unsigned long pickerTag_=0;
 GraphicsOptions options_;WorldSettings world_;CityDocument cityDocument_=CityDocument::defaults();std::unique_ptr<CityRender> cityRender_;Config config_;Sample last_{};RoadDocument sceneRoad_;bool customRoad_=false,testMode_=true;
 bool follow_=true,wire_=false,frontVisible_=true,enabled_=true;double length_=4.205,roadLength_=300,camZ_=1.4,r_=0.31718,lastS_=0,lastY_=0,lastRenderMs_=0;
 int pickedWheel_=-1,pickedCar_=0;
 void updateCar(std::vector<Part>&,double,double,double,double,const std::array<Wheel,4>*,bool braking);
 void buildCar(std::vector<Part>&,const Config&,bool);
 void setCamera(double);void setupLighting();void buildOverlays();void updateOverlays(const Sample&);void pick();void updatePick();
 public:std::function<void(int)> wheelPicked;explicit Scene(QVTKOpenGLNativeWidget*);~Scene();void rebuild(const Config&);void update(const Sample&);void setFollow(bool);void setWire(bool);void setFront(bool);void overview();void render();double lastRenderMs()const{return lastRenderMs_;}void setCameraMode(int);const GraphicsOptions& options()const{return options_;}void setOptions(const GraphicsOptions&);
 const WorldSettings& worldSettings()const{return world_;}void setWorldSettings(const WorldSettings&);
 void setCityMode(bool city,const CityDocument&,const Config&);
 void setTestMode(bool testMode);bool testMode()const{return testMode_;}
 void applyLabStyle(int representation,bool pbr,bool edges,double metallic,double roughness,
                    double opacity,double keyLight,double azimuth,bool fxaa);static bool validObj(const QString&);
 void applyEgoPaint(const QColor&,double metallic,double roughness);
};
}
