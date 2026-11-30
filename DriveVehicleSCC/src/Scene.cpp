#include <vtkOpenGLRenderer.h>
#include <vtkRenderStepsPass.h>
#include <vtkToneMappingPass.h>
#include "Scene.h"
#include "CityRender.h"
#include "World.h"
#include <QVTKOpenGLNativeWidget.h>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <vtkActor.h>
#include <vtkArrowSource.h>
#include <vtkBillboardTextActor3D.h>
#include <vtkCallbackCommand.h>
#include <vtkCamera.h>
#include <vtkCommand.h>
#include <vtkCubeSource.h>
#include <vtkCylinderSource.h>
#include <vtkDataArray.h>
#include <vtkFloatArray.h>
#include <vtkAlgorithmOutput.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkImageData.h>
#include <vtkLight.h>
#include <vtkLineSource.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkNew.h>
#include <vtkObjectFactory.h>
#include <vtkOBJReader.h>
#include <vtkPlaneSource.h>
#include <vtkPointData.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataNormals.h>
#include <vtkPropPicker.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkSphereSource.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkTexture.h>
#include <vtkTransform.h>
#include <vtkTransformFilter.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
namespace scc {
using Actor=vtkSmartPointer<vtkActor>;
static constexpr double pi=3.141592653589793;
// Screen coordinates supplied by VTK are bottom-left origin (physical pixels).
static bool inInset(vtkRenderWindowInteractor* i,vtkRenderer* inset){
 if(!i||!inset||!inset->GetDraw()||!i->GetRenderWindow())return false;
 auto* size=i->GetRenderWindow()->GetSize();auto* pos=i->GetEventPosition();
 if(size[0]<=0||size[1]<=0)return false;
 auto* vp=inset->GetViewport();double x=double(pos[0])/size[0],y=double(pos[1])/size[1];
 return x>=vp[0]&&x<=vp[2]&&y>=vp[1]&&y<=vp[3];
}
// Orbit in the world-Z frame rather than rolling the road with the trackball.
// VTK continues to handle panning, dolly, button state and render events.
class RoadCameraStyle final : public vtkInteractorStyleTrackballCamera {
public:
 static RoadCameraStyle* New();
 vtkTypeMacro(RoadCameraStyle,vtkInteractorStyleTrackballCamera);
 void configure(vtkRenderer* main,vtkRenderer* inset,const bool* follow,const int* mode){
  main_=main;inset_=inset;follow_=follow;mode_=mode;SetDefaultRenderer(main);
 }
 void OnLeftButtonDown() override {if(allowed()&&!Interactor->GetControlKey())Superclass::OnLeftButtonDown();}
 void OnMiddleButtonDown() override {if(allowed())Superclass::OnMiddleButtonDown();}
 void OnRightButtonDown() override {if(allowed())Superclass::OnRightButtonDown();}
 void OnMouseWheelForward() override {if(allowed())Superclass::OnMouseWheelForward();}
 void OnMouseWheelBackward() override {if(allowed())Superclass::OnMouseWheelBackward();}
 void OnChar() override {} // avoid VTK default R/F/W/S shortcuts changing the preset or scene
 void Rotate() override {
  if(!Interactor||!main_||locked())return;
  SetCurrentRenderer(main_);
  auto* cam=main_->GetActiveCamera();
  // Bird/side presets retain their orthographic viewing direction.
  if(cam->GetParallelProjection()){Superclass::Pan();return;}
  auto* now=Interactor->GetEventPosition();auto* prev=Interactor->GetLastEventPosition();
  const double dx=now[0]-prev[0],dy=now[1]-prev[1];
  if(dx==0&&dy==0)return;
  const auto* f=cam->GetFocalPoint();const auto* p=cam->GetPosition();
  const double x=p[0]-f[0],y=p[1]-f[1],z=p[2]-f[2];
  const double horizontal=std::hypot(x,y),distance=std::hypot(horizontal,z);
  if(!std::isfinite(distance)||distance<1e-6)return;
  const double yaw=std::atan2(y,x)-.006*dx;
  const double pitch=std::clamp(std::atan2(z,horizontal)+.006*dy,
      (follow_&&*follow_?5.0:-80.0)*pi/180.0,85.0*pi/180.0);
  const double r=distance*std::cos(pitch);
  cam->SetPosition(f[0]+r*std::cos(yaw),f[1]+r*std::sin(yaw),f[2]+distance*std::sin(pitch));
  cam->SetViewUp(0,0,1);cam->OrthogonalizeViewUp();
  if(GetAutoAdjustCameraClippingRange())main_->ResetCameraClippingRange();
  Interactor->Render();
 }
private:
 vtkRenderer* main_=nullptr;vtkRenderer* inset_=nullptr;
 const bool* follow_=nullptr;const int* mode_=nullptr;
 bool locked()const{return follow_&&mode_&&*follow_&&*mode_==1;}
 bool allowed()const{return Interactor&&main_&&!locked()&&!inInset(Interactor,inset_);}
};
vtkStandardNewMacro(RoadCameraStyle);

GraphicsOptions GraphicsOptions::load(){QSettings s("KMU","DriveVehicleSCC");s.beginGroup("Graphics");GraphicsOptions o;o.egoObj=s.value("egoObj").toString();o.leadObj=s.value("leadObj").toString();o.texture=s.value("texture",true).toBool();o.pbr=s.value("pbr",true).toBool();o.shadows=s.value("shadows",false).toBool();o.environment=s.value("environment",true).toBool();o.forces=s.value("forces",false).toBool();o.slipColors=s.value("slipColors",false).toBool();o.sccInfo=s.value("sccInfo",true).toBool();o.fxaa=s.value("fxaa",false).toBool();o.citySky=s.value("citySky",true).toBool();o.cityIBL=s.value("cityIBL",false).toBool();o.citySSAO=s.value("citySSAO",false).toBool();o.camera=std::clamp(s.value("camera",0).toInt(),0,3);
 o.cityDetail=std::clamp(s.value("cityDetail",1).toInt(),0,1);o.cityLightMode=std::clamp(s.value("cityLightMode",0).toInt(),0,2);o.citySunElevation=std::clamp(s.value("citySunElevation",45.).toDouble(),5.,85.);
 // City-specific settings: migrate old dark defaults once, without changing Test Mode lights.
 o.citySkyMode=std::clamp(s.value("citySkyMode",0).toInt(),0,3);o.citySkyline=s.value("citySkyline",true).toBool();
 o.citySun=std::clamp(s.value("citySun",1.45).toDouble(),0.,4.);o.cityAmbient=std::clamp(s.value("cityAmbient",.32).toDouble(),0.,2.);o.cityExposure=std::clamp(s.value("cityExposure",0.).toDouble(),-2.,2.);
 if(s.value("cityLightingRevision",0).toInt()<1){o.citySky=true;o.cityIBL=false;o.cityLightMode=0;o.citySunElevation=60.;o.citySkyMode=0;}
 o.cityFill=std::clamp(s.value("cityFill",.12).toDouble(),0.,1.);o.cityShadows=s.value("cityShadows",false).toBool();o.cityTone=s.value("cityTone",false).toBool();
 if(s.value("cityLightingRevision",0).toInt()<2){o.citySun=1.45;o.cityAmbient=.32;o.cityExposure=0.;o.cityFill=.12;o.citySunElevation=45.;o.cityShadows=false;o.citySSAO=false;o.cityTone=false;}
 o.representation=std::clamp(s.value("representation",0).toInt(),0,2);
 if(s.value("cityLightingRevision",0).toInt()<3)o.cityIBL=false;
 o.bodyEdges=s.value("bodyEdges",false).toBool();
 o.egoPaint=QColor(s.value("egoPaint").toString());
 o.egoPaintMetallic=std::clamp(s.value("egoPaintMetallic",-1.).toDouble(),-1.,1.);
 o.egoPaintRoughness=std::clamp(s.value("egoPaintRoughness",-1.).toDouble(),-1.,1.);
 o.bodyMetallic=std::clamp(s.value("bodyMetallic",.36).toDouble(),0.,1.);
 o.bodyRoughness=std::clamp(s.value("bodyRoughness",.34).toDouble(),.05,1.);
 o.bodyOpacity=std::clamp(s.value("bodyOpacity",1.).toDouble(),.2,1.);
 o.keyLight=std::clamp(s.value("keyLight",1.).toDouble(),.05,3.);
 o.lightAzimuth=std::clamp(s.value("lightAzimuth",-45.).toDouble(),-180.,180.);return o;}
void GraphicsOptions::save()const{QSettings s("KMU","DriveVehicleSCC");s.beginGroup("Graphics");s.setValue("egoObj",egoObj);s.setValue("leadObj",leadObj);s.setValue("texture",texture);s.setValue("pbr",pbr);s.setValue("shadows",shadows);s.setValue("environment",environment);s.setValue("forces",forces);s.setValue("slipColors",slipColors);s.setValue("sccInfo",sccInfo);s.setValue("fxaa",fxaa);s.setValue("citySky",citySky);s.setValue("cityIBL",cityIBL);s.setValue("citySSAO",citySSAO);s.setValue("camera",camera);s.setValue("representation",representation);
 s.setValue("cityLightingRevision",3);s.setValue("cityFill",cityFill);s.setValue("cityShadows",cityShadows);s.setValue("cityTone",cityTone);s.setValue("citySkyMode",citySkyMode);s.setValue("citySkyline",citySkyline);s.setValue("citySun",citySun);s.setValue("cityAmbient",cityAmbient);s.setValue("cityExposure",cityExposure);s.setValue("cityDetail",cityDetail);s.setValue("cityLightMode",cityLightMode);s.setValue("citySunElevation",citySunElevation);
 s.setValue("bodyEdges",bodyEdges);s.setValue("bodyMetallic",bodyMetallic);
 s.setValue("egoPaint",egoPaint.isValid()?egoPaint.name():QString());
 s.setValue("egoPaintMetallic",egoPaintMetallic);s.setValue("egoPaintRoughness",egoPaintRoughness);
 s.setValue("bodyRoughness",bodyRoughness);s.setValue("bodyOpacity",bodyOpacity);
 s.setValue("keyLight",keyLight);s.setValue("lightAzimuth",lightAzimuth);}
static Actor fromPort(vtkAlgorithmOutput*p,double r,double g,double b){vtkNew<vtkPolyDataMapper> m;m->SetInputConnection(p);auto a=Actor::New();a->SetMapper(m);a->GetProperty()->SetColor(r,g,b);a->GetProperty()->SetInterpolationToPhong();return a;}
static Actor cube(double l,double w,double h,double r,double g,double b){vtkNew<vtkCubeSource> s;s->SetXLength(l);s->SetYLength(w);s->SetZLength(h);return fromPort(s->GetOutputPort(),r,g,b);}
static Actor cylinder(double r,double w,double red,double green,double blue){vtkNew<vtkCylinderSource> s;s->SetRadius(r);s->SetHeight(w);s->SetResolution(64);return fromPort(s->GetOutputPort(),red,green,blue);}
static vtkSmartPointer<vtkPolyData> readObj(const QString&path){
 if(path.isEmpty()||!QFileInfo(path).isFile())return nullptr;
 vtkNew<vtkOBJReader> r;auto fn=QFile::encodeName(path);r->SetFileName(fn.constData());r->Update();auto* p=r->GetOutput();if(!p||p->GetNumberOfPoints()<4||p->GetNumberOfPolys()<1)return nullptr;double b[6];p->GetBounds(b);for(int i=0;i<6;++i)if(!std::isfinite(b[i]))return nullptr;for(int i=0;i<3;++i)if(b[2*i+1]-b[2*i]<1e-9)return nullptr;auto out=vtkSmartPointer<vtkPolyData>::New();out->DeepCopy(p);return out;
}
bool Scene::validObj(const QString&p){return p.isEmpty()||bool(readObj(p));}
static Actor mesh(const QString&path,double L,double W,double H,double z0,double r,double g,double b,bool fit){auto data=readObj(path);if(!data)return nullptr;vtkNew<vtkTransform> t;double bounds[6];data->GetBounds(bounds);if(fit){t->Translate(0,0,z0);t->Scale(L/(bounds[1]-bounds[0]),W/(bounds[3]-bounds[2]),H/(bounds[5]-bounds[4]));t->Translate(-bounds[0],-(bounds[2]+bounds[3])*.5,-bounds[4]);}else t->Scale(L,W,H);vtkNew<vtkTransformFilter> tf;tf->SetInputData(data);tf->SetTransform(t);vtkNew<vtkPolyDataNormals> normals;normals->SetInputConnection(tf->GetOutputPort());normals->ConsistencyOn();normals->AutoOrientNormalsOn();normals->SplittingOn();normals->SetFeatureAngle(45);return fromPort(normals->GetOutputPort(),r,g,b);}
static QString asset(const char*n){return QDir(QCoreApplication::applicationDirPath()).filePath(QString("assets/")+n);}
static void material(vtkActor*a,bool pbr,double metallic,double rough){auto*p=a->GetProperty();if(pbr){p->SetInterpolationToPBR();p->SetMetallic(metallic);p->SetRoughness(rough);}else{p->SetInterpolationToPhong();p->SetSpecular(.45);p->SetSpecularPower(35);}}
static vtkSmartPointer<vtkTexture> asphalt(){vtkNew<vtkImageData> im;im->SetDimensions(128,128,1);im->AllocateScalars(VTK_UNSIGNED_CHAR,3);std::uint32_t seed=18071;for(int y=0;y<128;y++)for(int x=0;x<128;x++){seed=1664525u*seed+1013904223u;auto*p=static_cast<unsigned char*>(im->GetScalarPointer(x,y,0));int s=64+int((seed>>24)%28);p[0]=s;p[1]=s+1;p[2]=s+2;}auto t=vtkSmartPointer<vtkTexture>::New();t->SetInputData(im);t->RepeatOn();t->InterpolateOn();return t;}
static Actor roadSurface(double L,double W,bool tex){vtkNew<vtkPlaneSource> p;p->SetOrigin(-L,-W/2,0);p->SetPoint1(0,-W/2,0);p->SetPoint2(-L,W/2,0);p->Update();auto*uv=p->GetOutput()->GetPointData()->GetTCoords();for(vtkIdType i=0;i<uv->GetNumberOfTuples();++i){double a[2];uv->GetTuple(i,a);uv->SetTuple2(i,a[0]*L/2,a[1]*W/2);}uv->Modified();auto a=fromPort(p->GetOutputPort(),tex?1:.28,tex?1:.30,tex?1:.32);if(tex)a->SetTexture(asphalt());return a;}

// Curved test road. All road geometry and controller waypoints are sampled from
// the same authored global XY .sccroad definition. Render frame: (-X, +Y, Z).
static Actor roadRibbon(const RoadDocument&road,bool tex){
 const auto&v=road.path();vtkNew<vtkPoints> pts;vtkNew<vtkCellArray> cells;
 vtkNew<vtkFloatArray> uv;uv->SetNumberOfComponents(2);uv->SetName("TCoords");
 const double half=road.width()*.5;
 for(const auto&g:v){double nx=-std::sin(g.heading),ny=std::cos(g.heading);
  pts->InsertNextPoint(-(g.x+half*nx),g.y+half*ny,.005);
  pts->InsertNextPoint(-(g.x-half*nx),g.y-half*ny,.005);
  uv->InsertNextTuple2(g.s/4.,0);uv->InsertNextTuple2(g.s/4.,road.width()/4.);
 }
 for(vtkIdType i=0;i+1<vtkIdType(v.size());++i){
  cells->InsertNextCell(3);cells->InsertCellPoint(i*2);cells->InsertCellPoint((i+1)*2);cells->InsertCellPoint(i*2+1);
  cells->InsertNextCell(3);cells->InsertCellPoint((i+1)*2);cells->InsertCellPoint((i+1)*2+1);cells->InsertCellPoint(i*2+1);
 }
 vtkNew<vtkPolyData> data;data->SetPoints(pts);data->SetPolys(cells);data->GetPointData()->SetTCoords(uv);
 vtkNew<vtkPolyDataMapper> m;m->SetInputData(data);auto actor=Actor::New();actor->SetMapper(m);
 actor->GetProperty()->SetColor(tex?1.0:.27,tex?1.0:.29,tex?1.0:.32);
 actor->GetProperty()->SetAmbient(.25);if(tex)actor->SetTexture(asphalt());
 actor->PickableOff();return actor;
}
static Actor roadLine(const RoadDocument&road,double offset,double z,double r,double g,double b){
 vtkNew<vtkPoints> p;vtkNew<vtkCellArray> cells;const auto&v=road.path();
 cells->InsertNextCell(vtkIdType(v.size()));
 for(const auto&q:v){double nx=-std::sin(q.heading),ny=std::cos(q.heading);
  auto id=p->InsertNextPoint(-(q.x+offset*nx),q.y+offset*ny,z);cells->InsertCellPoint(id);}
 vtkNew<vtkPolyData> poly;poly->SetPoints(p);poly->SetLines(cells);
 vtkNew<vtkPolyDataMapper> map;map->SetInputData(poly);auto a=Actor::New();a->SetMapper(map);
 a->GetProperty()->SetColor(r,g,b);a->GetProperty()->LightingOff();a->GetProperty()->SetLineWidth(offset==0?3:2);a->PickableOff();return a;
}

static Actor arrow(double r,double g,double b){vtkNew<vtkArrowSource> a;a->SetTipResolution(16);a->SetShaftResolution(12);auto p=fromPort(a->GetOutputPort(),r,g,b);p->PickableOff();p->GetProperty()->LightingOff();return p;}
static void vectorAt(vtkActor*a,double x,double y,double z,double value,double scale,bool vertical){double len=std::min(3.0,std::abs(value)*scale);a->SetVisibility(std::isfinite(len)&&len>.025);if(!std::isfinite(len)||len<=.025)return;a->SetPosition(x,y,z);a->SetScale(len,.22,.22);a->SetOrientation(0,vertical?-90:0,vertical?0:(value>0?180:0));}
static void line(vtkActor*a,double x0,double x1,double y,double z){vtkNew<vtkLineSource> l;l->SetPoint1(x0,y,z);l->SetPoint2(x1,y,z);auto*m=vtkPolyDataMapper::SafeDownCast(a->GetMapper());m->SetInputConnection(l->GetOutputPort());}
Scene::Scene(QVTKOpenGLNativeWidget*w):widget_(w),options_(GraphicsOptions::load()),world_(WorldSettings::load()){
 window_=vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();main_=vtkSmartPointer<vtkRenderer>::New();front_=vtkSmartPointer<vtkRenderer>::New();widget_->setRenderWindow(window_);window_->SetNumberOfLayers(2);window_->AddRenderer(main_);window_->AddRenderer(front_);front_->SetViewport(.73,.72,1,1);front_->SetLayer(1);front_->PreserveColorBufferOff();front_->InteractiveOff();front_->GetActiveCamera()->SetViewAngle(60);vtkNew<RoadCameraStyle> style;style->configure(main_,front_,&follow_,&options_.camera);window_->GetInteractor()->SetInteractorStyle(style);
 pickerCallback_=vtkSmartPointer<vtkCallbackCommand>::New();pickerCallback_->SetClientData(this);pickerCallback_->SetCallback([](vtkObject*o,unsigned long,void*ptr,void*){auto*i=vtkRenderWindowInteractor::SafeDownCast(o);if(i&&i->GetControlKey()){auto*self=static_cast<Scene*>(ptr);if(!inInset(i,self->front_))self->pick();}});pickerTag_=window_->GetInteractor()->AddObserver(vtkCommand::LeftButtonPressEvent,pickerCallback_,1.0);
}
Scene::~Scene(){if(window_&&window_->GetInteractor()){if(pickerTag_)window_->GetInteractor()->RemoveObserver(pickerTag_);window_->GetInteractor()->SetInteractorStyle(nullptr);}}
void Scene::setupLighting(){
 for(auto* ren:{main_.GetPointer(),front_.GetPointer()}){
  ren->SetBackground(.40,.65,.85);ren->SetBackground2(.75,.87,.96);ren->GradientBackgroundOn();ren->AutomaticLightCreationOff();ren->RemoveAllLights();
  auto light=[&](double x,double y,double z,double r,double g,double b,double intensity,double shadow=1.){vtkNew<vtkLight> l;l->SetLightTypeToSceneLight();l->SetPosition(x,y,z);l->SetFocalPoint(0,0,0);l->SetColor(r,g,b);l->SetIntensity(intensity);l->SetShadowAttenuation(shadow);ren->AddLight(l);};
  const double e=(testMode_?54.:options_.citySunElevation)*pi/180,az=options_.lightAzimuth*pi/180;
  const double x=40*std::cos(az),y=40*std::sin(az),z=40*std::tan(e);
  if(testMode_){ren->SetBackground(.18,.28,.40);ren->SetBackground2(.63,.78,.91);light(x,y,z,1,.96,.88,.95*options_.keyLight*world_.worldBrightness);light(-20,35,20,.78,.88,1,.35*options_.keyLight*world_.worldBrightness);}
  else{
   const double gain=options_.cityTone&&!options_.cityShadows&&!options_.citySSAO?1.:std::exp2(options_.cityExposure);double sun=options_.citySun*gain,ambient=options_.cityFill*gain;
   if(options_.cityLightMode==1){ren->SetBackground(.24,.20,.32);ren->SetBackground2(.88,.57,.36);sun*=.48;ambient*=.55;light(x,y,z,1,.69,.42,sun);}
   else if(options_.cityLightMode==2){ren->SetBackground(.025,.035,.085);ren->SetBackground2(.095,.13,.22);sun*=.09;ambient*=.15;light(x,y,z,.55,.68,1,sun);}
   else light(x,y,z,1,.97,.91,sun);
   // Opposite fill and hemispheric approximation. No fake point-light falloff.
   // IBL supplies the fill; with shadows enabled only the sun is present.
   if(!options_.cityShadows && (!options_.cityIBL||!options_.pbr||options_.cityLightMode!=0)){light(-x,-y,35,.93,.96,1,ambient,0.);}
  }
  const bool shadows=testMode_?options_.shadows&&ren==main_.GetPointer():options_.cityShadows;
  ren->SetUseFXAA(options_.fxaa);ren->SetUseShadows(shadows);
  if(auto* gl=vtkOpenGLRenderer::SafeDownCast(ren)){gl->SetPass(nullptr);
   // Tone mapping is an opt-in alternative to native shadow/SSAO passes.
   if(!testMode_&&options_.cityTone&&!shadows&&!options_.citySSAO){vtkNew<vtkRenderStepsPass> steps;vtkNew<vtkToneMappingPass> tone;tone->SetDelegatePass(steps);tone->SetToneMappingType(vtkToneMappingPass::GenericFilmic);tone->SetExposure(std::exp2(options_.cityExposure));gl->SetPass(tone);}}

 }
}
void Scene::buildCar(std::vector<Part>&parts,const Config&c,bool ego){auto v=[&](const char*k){return c.d(std::string("vehicle.")+k);};double L=v("length"),W=v("width"),H=v("height");double red=ego?.10:.83,green=ego?.38:.31,blue=ego?.70:.06;auto add=[&](Actor a,double x,double y,double z,int wheel=-1,bool brake=false,bool paint=false,bool rubber=false){if(!a)return;if(paint){material(a,options_.pbr,options_.bodyMetallic,options_.bodyRoughness);
   if(ego&&options_.egoPaint.isValid()){
    const auto& color=options_.egoPaint;
    a->GetProperty()->SetColor(color.redF(),color.greenF(),color.blueF());
   }
   if(ego&&options_.egoPaintRoughness>=0.){
    const double rough=options_.egoPaintRoughness;
    material(a,options_.pbr,options_.egoPaintMetallic,rough);
    if(!options_.pbr){
     a->GetProperty()->SetSpecular(.65*(1.-rough));
     a->GetProperty()->SetSpecularPower(5.+70.*(1.-rough));
    }
   }
   a->GetProperty()->SetOpacity(options_.bodyOpacity);
   a->GetProperty()->SetEdgeVisibility(options_.bodyEdges?1:0);}
  parts.push_back({a,x,y,z,wheel,brake,paint,rubber});main_->AddActor(a);if(!ego)front_->AddActor(a);};
 auto external=ego?options_.egoObj:options_.leadObj;
 auto body=mesh(external,L,W,std::max(.05,H-.16),.16,red,green,blue,true);
 if(ego&&!testMode_&&!body){
  const auto tesla=CityRender::buildTeslaEgo(c,options_.texture,options_.pbr);
  if(!tesla.empty()){
   for(const auto& part:tesla){
    add(part.actor,part.x,part.y,part.z,part.wheel,part.brake,part.paint);
    if(part.wheel>=0){
     wheelPos_[part.wheel]={part.x,part.y,part.z};
     parts.back().reverseSpin=true;
    }
   }
   return;
  }
 }
 bool custom=bool(body);if(!body)body=mesh(asset("suv_body.obj"),L,W,H,0,red,green,blue,false);if(body){material(body,options_.pbr,.36,.34);add(body,0,0,0,-1,false,true);}else add(cube(L,W*.94,H*.43,red,green,blue),L*.5,0,r_+H*.18,-1,false,true);
 if(!custom){auto cabin=mesh(asset("suv_cabin.obj"),L,W,H,0,.12,.21,.29,false);if(cabin){material(cabin,options_.pbr,.18,.25);add(cabin,0,0,0);}else add(cube(L*.52,W*.80,H*.39,.12,.21,.29),L*.53,0,H*.805);add(cube(L*.26,W*.73,.025,red,green,blue),L*.60,0,H*.965,-1,false,true);}
 for(int i=0;i<4;i++){bool f=i<2;double x=L-v(f?"front_axle_x":"rear_axle_x"),y=(i%2==0?1:-1)*v(f?"track_front":"track_rear")*.5;double side=i%2==0?1:-1,outer=y+side*(c.d("tire.width")*.5+.006);if(ego)wheelPos_[i]={x,y,r_};add(cylinder(r_,c.d("tire.width"),.075,.08,.09),x,y,r_,i,false,false,true);auto rim=cylinder(r_*.68,.024,.60,.63,.67);material(rim,options_.pbr,.65,.30);add(rim,x,outer,r_,i); // offset spokes are positioned about wheel center, so orientation rotates visibly
 add(cube(r_*.13,.032,r_*1.23,.21,.24,.27),x,outer+side*.016,r_,i);add(cube(r_*1.23,.032,r_*.13,.21,.24,.27),x,outer+side*.016,r_,i);
 }
 for(int i:{-1,1}){add(cube(.055,W*.21,.075,.96,.95,.79),.025,W*.30*i,H*.43);add(cube(.055,W*.22,.08,.46,.025,.025),L-.025,W*.30*i,H*.47,-1,true);}
}
void Scene::buildOverlays(){auto add=[&](Actor a){a->PickableOff();main_->AddActor(a);return a;};for(int i=0;i<4;i++){fx_[i]=add(arrow(1,.46,.12));fz_[i]=add(arrow(.20,.83,.98));}velocity_=add(arrow(.18,.87,.43));accel_=add(arrow(.94,.23,.26));vtkNew<vtkSphereSource> sph;sph->SetRadius(.10);cg_=add(fromPort(sph->GetOutputPort(),.98,.82,.16));vtkNew<vtkLineSource> l;gapLine_=add(fromPort(l->GetOutputPort(),.18,.87,.98));gapLine_->GetProperty()->SetLineWidth(3);desiredGap_=add(cube(1,.075,.025,.20,.88,.38));desiredGap_->GetProperty()->LightingOff();targetBox_=add(cube(length_+.12,config_.d("vehicle.width")+.12,config_.d("vehicle.height")+.10,.98,.68,.15));targetBox_->GetProperty()->SetRepresentationToWireframe();targetBox_->GetProperty()->SetLineWidth(2);targetBox_->GetProperty()->LightingOff();
 gapText_=vtkSmartPointer<vtkBillboardTextActor3D>::New();targetText_=vtkSmartPointer<vtkBillboardTextActor3D>::New();for(auto*text:{gapText_.GetPointer(),targetText_.GetPointer()}){text->PickableOff();text->GetTextProperty()->SetFontSize(15);text->GetTextProperty()->SetColor(1,1,1);text->GetTextProperty()->SetBackgroundColor(.08,.12,.17);text->GetTextProperty()->SetBackgroundOpacity(.72);main_->AddActor(text);}
 hud_=vtkSmartPointer<vtkTextActor>::New();pickText_=vtkSmartPointer<vtkTextActor>::New();for(auto*t:{hud_.GetPointer(),pickText_.GetPointer()}){t->PickableOff();t->GetTextProperty()->SetFontSize(15);t->GetTextProperty()->SetColor(.95,.98,1);t->GetTextProperty()->SetBackgroundColor(.06,.09,.13);t->GetTextProperty()->SetBackgroundOpacity(.75);main_->AddViewProp(t);}hud_->SetPosition(12,12);pickText_->SetPosition(12,110);
 vtkNew<vtkSphereSource> marker;marker->SetRadius(.26);marker->SetThetaResolution(12);marker->SetPhiResolution(10);
 lookaheadMarker_=add(fromPort(marker->GetOutputPort(),.1,.93,.97));
 projectionMarker_=add(fromPort(marker->GetOutputPort(),1,.70,.17));
 lookaheadMarker_->GetProperty()->LightingOff();projectionMarker_->GetProperty()->LightingOff();
 front_->AddActor(lookaheadMarker_);front_->AddActor(projectionMarker_);
 lookaheadMarker_->SetVisibility(0);projectionMarker_->SetVisibility(0);
}
void Scene::rebuild(const Config&c){config_=c;main_->RemoveAllViewProps();front_->RemoveAllViewProps();
 main_->UseSSAOOff();for(auto* ren:{main_.GetPointer(),front_.GetPointer()}){ren->UseImageBasedLightingOff();ren->SetEnvironmentTexture(nullptr,false);}
 cityRender_.reset();ego_.clear();lead_.clear();road_.clear();customRoad_=false;pickedWheel_=-1;pickedCar_=0;length_=c.d("vehicle.length");roadLength_=c.d("road.length");r_=c.d("tire.nom_radius");camZ_=c.d("vehicle.height")*.86;enabled_=c.d("scenario.lead_enabled")!=0;setupLighting();double W=c.d("road.width");auto add=[&](Actor a,double x,double y,double z){a->SetPosition(x,y,z);a->PickableOff();road_.push_back(a);main_->AddActor(a);front_->AddActor(a);};
 if(!testMode_){cityRender_=std::make_unique<CityRender>();cityRender_->build(main_,front_,cityDocument_,options_.texture,options_.pbr,options_.cityDetail,options_.citySkyline);for(auto* ren:{main_.GetPointer(),front_.GetPointer()})World::addCitySky(ren,options_.citySky&&options_.cityLightMode==0?options_.citySkyMode:2,options_.cityIBL&&options_.pbr&&options_.cityLightMode==0,options_.cityAmbient*(options_.cityTone&&!options_.cityShadows&&!options_.citySSAO?1.:std::exp2(options_.cityExposure)));main_->SetUseSSAO(options_.citySSAO&&!options_.cityShadows);main_->SetSSAORadius(1.5);main_->SetSSAOBias(.04);main_->SetSSAOKernelSize(32);main_->SetSSAOBlur(true);}
 else if(c.d("scenario.lateral_mode")==3){
  auto snap=c.values.find("road.snapshot");
  sceneRoad_=snap!=c.values.end()&&!snap->second.empty()?RoadDocument::fromInline(snap->second):RoadDocument::load(c.values.at("road.file"));customRoad_=true;
  add(roadRibbon(sceneRoad_,options_.texture),0,0,0);
  add(roadLine(sceneRoad_,0,.047,1,.72,.10),0,0,0);
  add(roadLine(sceneRoad_,sceneRoad_.width()*.49,.047,.95,.95,.86),0,0,0);
  add(roadLine(sceneRoad_,-sceneRoad_.width()*.49,.047,.95,.95,.86),0,0,0);
 }
 else{
  add(cube(roadLength_+12,W+24,.08,.20,.34,.19),-roadLength_/2,0,-.055);
  add(roadSurface(roadLength_,W,options_.texture),0,0,.001);
  for(double y:{-W*.46,W*.46})add(cube(roadLength_,.10,.012,.93,.93,.87),-roadLength_/2,y,.009);
  if(options_.environment){for(double y:{-W*.5-1.0,W*.5+1.0}){
    add(cube(roadLength_,.09,.17,.62,.66,.70),-roadLength_/2,y,.65);
    double step=std::max(10.0,roadLength_/90);
    for(double s=0;s<=roadLength_;s+=step){add(cube(.11,.11,.68,.56,.58,.60),-s,y,.34);add(cube(.14,.15,.11,.87,.68,.19),-s,y,.72);}}
   double step=std::max(24.,roadLength_/45);
   for(double s=8;s<roadLength_;s+=step)for(double y:{-W*.5-5.,W*.5+5.}){
    auto trunk=cube(.22,.22,1.6,.34,.22,.13);add(trunk,-s,y,.8);
    vtkNew<vtkSphereSource> sp;sp->SetRadius(1);sp->SetThetaResolution(12);sp->SetPhiResolution(10);
    auto tree=fromPort(sp->GetOutputPort(),.19,.36,.17);tree->SetScale(.8,.8,1.5);add(tree,-s,y,2.2);}
  }
 }
 if(c.d("scenario.lateral_mode")!=0&&std::abs(c.d("road.path_amplitude_m"))>1e-9){
  vtkNew<vtkPoints> pts;vtkNew<vtkCellArray> lines;
  const int n=std::max(2,int(std::ceil(roadLength_/1.5))+1);
  lines->InsertNextCell(n);
  for(int i=0;i<n;++i){const double s=roadLength_*i/(n-1);const auto ref=roadReference(c,s);
   auto id=pts->InsertNextPoint(-s,ref.y,.065);lines->InsertCellPoint(id);}
  vtkNew<vtkPolyData> lineData;lineData->SetPoints(pts);lineData->SetLines(lines);
  vtkNew<vtkPolyDataMapper> mapper;mapper->SetInputData(lineData);
  auto lineActor=Actor::New();lineActor->SetMapper(mapper);lineActor->GetProperty()->SetColor(1,.82,.15);
  lineActor->GetProperty()->SetLineWidth(4);lineActor->GetProperty()->LightingOff();lineActor->PickableOff();
  road_.push_back(lineActor);main_->AddActor(lineActor);front_->AddActor(lineActor);
 }
 buildCar(ego_,c,true);if(enabled_)buildCar(lead_,c,false);buildOverlays();setWire(wire_);setFront(frontVisible_);if(follow_)setCamera(lastS_);}
void Scene::updateCar(std::vector<Part>&p,double s,double y,double yaw,double steer,const std::array<Wheel,4>*w,bool braking){
 // Rotate each independent VTK actor around the vehicle CG, preserving wheel spin.
 const double rot=-yaw,cs=std::cos(rot),sn=std::sin(rot);
 const double pivot=length_-config_.d("vehicle.body_cg_x");
 for(auto&part:p){const double dx=part.x-pivot;
  part.actor->SetPosition(-s+pivot+dx*cs-part.y*sn,y+dx*sn+part.y*cs,part.z);
  if(part.wheel>=0){double angle=w?(*w)[part.wheel].angle:(s/r_);
    const double wheelSteer=part.wheel<2?steer:0;
    part.actor->SetOrientation(0,(part.reverseSpin?-angle:angle)*180/pi,-(yaw+wheelSteer)*180/pi);
  }else part.actor->SetOrientation(0,0,-yaw*180/pi);
  if(part.rubber){double slip=w&&options_.slipColors?std::min(1.,std::abs((*w)[part.wheel].slip)/.15):0;
    part.actor->GetProperty()->SetColor(.075+.87*slip,.08+.16*slip,.09-.05*slip);}
  if(part.brakeLamp){part.actor->GetProperty()->SetColor(braking?1:.46,braking?.10:.025,braking?.06:.025);
    part.actor->GetProperty()->SetAmbient(braking?1:.12);part.actor->GetProperty()->SetDiffuse(braking?0:.88);}
 }
}
void Scene::setCamera(double s){auto*cam=main_->GetActiveCamera();auto x=-s;const double y=lastY_;cam->ParallelProjectionOff();cam->SetViewUp(0,0,1);switch(options_.camera){case 1:cam->SetPosition(x+.12,y,camZ_);cam->SetFocalPoint(x-18,y,camZ_-.45);break;case 2:cam->ParallelProjectionOn();cam->SetPosition(x-8,y,48);cam->SetFocalPoint(x-8,y,0);cam->SetViewUp(-1,0,0);cam->SetParallelScale(20);break;case 3:cam->ParallelProjectionOn();cam->SetPosition(x-7,y-35,3);cam->SetFocalPoint(x-7,y,1);cam->SetParallelScale(13);break;default:cam->SetPosition(x+12,y-10,6.5);cam->SetFocalPoint(x+length_*.5,y,.65);break;}cam->SetViewAngle(60);cam->SetClippingRange(.05,roadLength_+150);}
void Scene::updateOverlays(const Sample&s){if(!hud_)return;
 const bool roadGt=config_.d("scenario.lateral_mode")==3;
 lookaheadMarker_->SetVisibility(roadGt);projectionMarker_->SetVisibility(roadGt);
 if(roadGt){lookaheadMarker_->SetPosition(-s.lateral.lookaheadX,s.lateral.lookaheadY,.33);
  projectionMarker_->SetPosition(-s.lateral.targetX,s.lateral.targetY,.33);}
 const bool lat=config_.d("scenario.lateral_mode")!=0;
 const double X=lat?s.lateral.x:s.egoS,Y=lat?s.lateral.y:0,theta=lat?-s.lateral.yaw:0;
 const double cs=std::cos(theta),sn=std::sin(theta),pivot=length_-config_.d("vehicle.body_cg_x");
 auto pos=[&](double u,double v){const double a=u-pivot;return std::array<double,2>{-X+pivot+a*cs-v*sn,Y+a*sn+v*cs};};
 double x=-X;for(int i=0;i<4;i++){auto&p=wheelPos_[i];auto&w=s.vehicle.wheels[i];auto q=pos(p[0],p[1]);vectorAt(fx_[i],q[0],q[1],.06,w.fx,.0007,false);vectorAt(fz_[i],q[0],q[1],p[2],w.fz,.00032,true);if(!options_.forces){fx_[i]->VisibilityOff();fz_[i]->VisibilityOff();}}double cx=-X+pivot,cy=Y,cz=config_.d("vehicle.body_cg_z");cg_->SetPosition(cx,cy,cz);cg_->SetVisibility(options_.forces);vectorAt(velocity_,cx,cy,cz+.28,s.egoV,.12,false);vectorAt(accel_,cx,cy,cz+.5,s.egoA,.45,false);if(!options_.forces){velocity_->VisibilityOff();accel_->VisibilityOff();}
 bool info=options_.sccInfo;bool target=info&&s.leadPresent&&s.valid&&std::isfinite(s.rd);double leadRear=-s.leadS+(s.cityMode?CityTraffic::carLength:length_);gapLine_->SetVisibility(info&&s.leadPresent&&std::isfinite(s.rd));gapText_->SetVisibility(gapLine_->GetVisibility());if(gapLine_->GetVisibility()){line(gapLine_,x,leadRear,-config_.d("road.width")*.40,.10);gapText_->SetPosition((x+leadRear)*.5,-config_.d("road.width")*.42,.36);char txt[100];std::snprintf(txt,sizeof txt,"RD %.1f m | RV %.1f km/h",s.rd,s.rv*3.6);gapText_->SetInput(txt);}double d=s.scc.desiredGap;bool desired=info&&s.valid&&std::isfinite(d)&&d>0;desiredGap_->SetVisibility(desired);if(desired){desiredGap_->SetScale(d,1,1);desiredGap_->SetPosition(x-d/2,config_.d("road.width")*.40,.04);}targetBox_->SetVisibility(target);targetText_->SetVisibility(target);if(target){double targetLength=s.cityMode?CityTraffic::carLength:length_;targetBox_->SetPosition(-s.leadS+targetLength/2,0,config_.d("vehicle.height")/2);targetText_->SetPosition(-s.leadS+targetLength/2,0,config_.d("vehicle.height")+.35);char txt[100];std::snprintf(txt,sizeof txt,"Target | %.1f km/h",s.leadV*3.6);targetText_->SetInput(txt);targetBox_->GetProperty()->SetColor(s.scc.aeb?1:.98,s.scc.aeb?.1:.68,.15);}
 char txt[350];auto ttc=std::isfinite(s.scc.ttc)?QString::number(s.scc.ttc,'f',1):QString("--");std::snprintf(txt,sizeof txt,"%s   t %.2f s | Ego %.1f km/h\nax %.2f / %.2f m/s2 | Gap set %.1f m | TTC %s\nYaw %.1f deg | r %.1f deg/s | ay %.2f m/s2 | Ey %.2f m",modeName(s.scc.mode),s.t,s.egoV*3.6,s.egoA,s.scc.desired,d,ttc.toLatin1().constData(),s.lateral.yaw*180/pi,s.lateral.yawRate*180/pi,s.lateral.ay,s.lateral.trackingError);hud_->SetInput(txt);hud_->SetVisibility(info||options_.forces);updatePick();}
void Scene::update(const Sample&s){last_=s;if(cityRender_)cityRender_->update(s.city);
 const bool lat=config_.d("scenario.lateral_mode")!=0;
 const double X=lat?s.lateral.x:s.egoS,Y=lat?s.lateral.y:0,psi=lat?s.lateral.yaw:0;
 updateCar(ego_,X,Y,psi,s.lateral.steer,&s.vehicle.wheels,s.pedal.brake>.01);
 if(enabled_)updateCar(lead_,s.leadS,0,0,0,nullptr,s.leadA<-.15);// Follow translation only: keep the user's orbit, pan, zoom, projection and view-up.
 if(follow_){auto* cam=main_->GetActiveCamera();const auto* cp=cam->GetPosition();const auto* cf=cam->GetFocalPoint();const std::array<double,3> p={cp[0],cp[1],cp[2]},f={cf[0],cf[1],cf[2]};const double dx=lastS_-X,dy=Y-lastY_;
 cam->SetPosition(p[0]+dx,p[1]+dy,p[2]);cam->SetFocalPoint(f[0]+dx,f[1]+dy,f[2]);}
 lastS_=X;lastY_=Y;
 auto*c=front_->GetActiveCamera();c->SetPosition(-X+.12,Y,camZ_);
 c->SetFocalPoint(-X-18*std::cos(psi),Y+18*std::sin(psi),camZ_-.6);c->SetViewUp(0,0,1);c->SetClippingRange(.05,roadLength_+80);updateOverlays(s);}
void Scene::pick(){auto*inter=window_->GetInteractor();int*p=inter->GetEventPosition();vtkNew<vtkPropPicker> picker;picker->Pick(p[0],p[1],0,main_);auto*a=picker->GetActor();pickedCar_=0;pickedWheel_=-1;if(a){for(auto&part:ego_)if(part.actor.GetPointer()==a){pickedCar_=1;pickedWheel_=part.wheel;break;}if(!pickedCar_)for(auto&part:lead_)if(part.actor.GetPointer()==a){pickedCar_=2;pickedWheel_=part.wheel;break;}}updatePick();if(pickedCar_==1&&pickedWheel_>=0&&wheelPicked&&inter->GetShiftKey())wheelPicked(pickedWheel_);render();}
void Scene::updatePick(){if(!pickText_)return;pickText_->SetVisibility(pickedCar_!=0);if(!pickedCar_)return;char b[300];if(pickedCar_==1&&pickedWheel_>=0){auto&w=last_.vehicle.wheels[pickedWheel_];const char*names[]={"FL","FR","RL","RR"};std::snprintf(b,sizeof b,"Ego %s | omega %.1f rad/s | slip %.3f\nFx %.0f N | Fz %.0f N | Drive %.0f Nm | Brake %.0f Nm",names[pickedWheel_],w.omega,w.slip,w.fx,w.fz,w.drive,w.brake);}else if(pickedCar_==1)std::snprintf(b,sizeof b,"Ego | %.1f km/h | ax %.2f m/s2 | Gear %d | RPM %.0f",last_.egoV*3.6,last_.egoA,last_.vehicle.gear,last_.vehicle.rpm);else std::snprintf(b,sizeof b,"Lead | %.1f km/h | ax %.2f m/s2 | RD %.1f m (prescribed motion)",last_.leadV*3.6,last_.leadA,last_.rd);pickText_->SetInput(b);}
void Scene::setFollow(bool b){follow_=b;if(b)setCamera(lastS_);}
void Scene::setCameraMode(int m){options_.camera=std::clamp(m,0,3);options_.save();follow_=true;setCamera(lastS_);}
void Scene::setOptions(const GraphicsOptions&o){options_=o;options_.save();rebuild(config_);update(last_);}
void Scene::setCityMode(bool city,const CityDocument& doc,const Config& c){testMode_=!city;cityDocument_=doc;rebuild(c);}
void Scene::setTestMode(bool testMode){testMode_=testMode;rebuild(config_);update(last_);}
void Scene::setWorldSettings(const WorldSettings&s){world_=s;world_.save();rebuild(config_);update(last_);}
void Scene::applyLabStyle(int representation,bool pbr,bool edges,double metallic,double roughness,
  double opacity,double keyLight,double azimuth,bool fxaa){
 auto o=options_;
 o.representation=std::clamp(representation,0,2);o.pbr=pbr;o.bodyEdges=edges;
 o.bodyMetallic=std::clamp(metallic,0.,1.);o.bodyRoughness=std::clamp(roughness,.05,1.);
 if(o.egoPaintRoughness>=0.){
  o.egoPaintMetallic=o.bodyMetallic;
  o.egoPaintRoughness=o.bodyRoughness;
 }
 o.bodyOpacity=std::clamp(opacity,.2,1.);o.keyLight=std::clamp(keyLight,.05,3.);
 o.lightAzimuth=std::clamp(azimuth,-180.,180.);o.fxaa=fxaa;
 wire_=false;setOptions(o);
}
void Scene::applyEgoPaint(const QColor& color,double metallic,double roughness){
 auto options=options_;
 options.egoPaint=color;
 options.egoPaintMetallic=std::clamp(metallic,0.,1.);
 options.egoPaintRoughness=std::clamp(roughness,.05,1.);
 setOptions(options);
}
void Scene::setWire(bool b){wire_=b;int rep=b?1:options_.representation;
 for(auto*list:{&ego_,&lead_})for(auto&p:*list){
  auto*prop=p.actor->GetProperty();
  if(rep==1)prop->SetRepresentationToWireframe();
  else if(rep==2){prop->SetRepresentationToPoints();prop->SetPointSize(3);}
  else prop->SetRepresentationToSurface();
 }}
void Scene::setFront(bool b){frontVisible_=b;front_->SetDraw(b?1:0);}
void Scene::overview(){follow_=false;auto*c=main_->GetActiveCamera();c->ParallelProjectionOff();
 if(customRoad_){const auto&pts=sceneRoad_.path();double xa=pts.front().x,xb=xa,ya=pts.front().y,yb=ya;
  for(const auto&p:pts){xa=std::min(xa,p.x);xb=std::max(xb,p.x);ya=std::min(ya,p.y);yb=std::max(yb,p.y);}
  double span=std::max(50.,std::max(xb-xa,yb-ya));c->SetFocalPoint(-(xa+xb)/2,(ya+yb)/2,0);
  c->SetPosition(-(xa+xb)/2-span*.65,(ya+yb)/2-span*.9,span*.85);
  c->SetViewUp(0,0,1);c->SetClippingRange(.1,span*8);return;}
 c->SetPosition(-roadLength_*.5,-roadLength_*.65,roadLength_*.52);c->SetFocalPoint(-roadLength_*.5,0,0);c->SetViewUp(0,0,1);c->SetClippingRange(.1,roadLength_*4);}
void Scene::render(){QElapsedTimer t;t.start();window_->Render();lastRenderMs_=t.nsecsElapsed()/1e6;}
}
