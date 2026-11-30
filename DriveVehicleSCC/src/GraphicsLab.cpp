#include "GraphicsLab.h"
#include "CityRender.h"
#include <QColorDialog>
#include <QIcon>
#include <QPixmap>
#include <QScrollArea>
#include <QVTKOpenGLNativeWidget.h>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <vtkActor.h>
#include <vtkAlgorithmOutput.h>
#include <vtkCamera.h>
#include <vtkCubeSource.h>
#include <vtkCylinderSource.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkImageData.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkLight.h>
#include <vtkNew.h>
#include <vtkOBJReader.h>
#include <vtkPlaneSource.h>
#include <vtkPNGWriter.h>
#include <vtkPointData.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataNormals.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkTextActor.h>
#include <vtkTextProperty.h>
#include <vtkTexture.h>
#include <vtkTexturedSphereSource.h>
#include <vtkTransform.h>
#include <vtkTransformFilter.h>
#include <vtkWindowToImageFilter.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include <utility>

namespace scc { namespace {
using Actor=vtkSmartPointer<vtkActor>;
struct PaintFinish {const char* name;double metallic,roughness;};
constexpr std::array<PaintFinish,4> paintFinishes{{
 {"Gloss",.12,.20},{"Metallic",.62,.27},{"Satin",.08,.50},{"Matte",.02,.86}}};

// These are presentation settings, not modifications to the vehicle simulation.
struct RenderStyle {
 int representation=0; // 0 surface, 1 wireframe, 2 points
 int shading=1; // 0 flat, 1 smooth (Phong interpolation)
 int material=0; // 0 Phong, 1 PBR (direct lights, no IBL environment)
 bool checker=false,edges=false,fxaa=false,parallel=false;
 QColor paint;
 double lightIntensity=1.0,azimuth=-40.0,roughness=.35,metallic=.18,viewAngle=42.0,opacity=1.0;
};
static QJsonObject toJson(const RenderStyle& s){
 QJsonObject o; o["representation"]=s.representation;o["shading"]=s.shading;
 o["material"]=s.material;o["checker"]=s.checker;o["edges"]=s.edges;
 o["fxaa"]=s.fxaa;o["parallel"]=s.parallel;o["lightIntensity"]=s.lightIntensity;
 o["azimuth"]=s.azimuth;o["roughness"]=s.roughness;o["metallic"]=s.metallic;
 o["viewAngle"]=s.viewAngle;o["opacity"]=s.opacity;
 if(s.paint.isValid())o["paint"]=s.paint.name();
 return o;
}
static RenderStyle fromJson(const QJsonObject&o){
 RenderStyle s;
 s.paint=QColor(o.value("paint").toString());
 auto number=[&](const char*k,double d,double lo,double hi){auto v=o.value(k);return v.isDouble()&&std::isfinite(v.toDouble())?std::clamp(v.toDouble(),lo,hi):d;};
 auto boolean=[&](const char*k,bool d){auto v=o.value(k);return v.isBool()?v.toBool():d;};
 s.representation=int(number("representation",0,0,2));s.shading=int(number("shading",1,0,1));
 s.material=int(number("material",0,0,1));s.checker=boolean("checker",false);
 s.edges=boolean("edges",false);s.fxaa=boolean("fxaa",false);s.parallel=boolean("parallel",false);
 s.lightIntensity=number("lightIntensity",1,.05,3);s.azimuth=number("azimuth",-40,-180,180);
 s.roughness=number("roughness",.35,.05,1);s.metallic=number("metallic",.18,0,1);
 s.viewAngle=number("viewAngle",42,15,100);s.opacity=number("opacity",1.0,.2,1);return s;
}
static vtkSmartPointer<vtkTexture> makeChecker(){
 vtkNew<vtkImageData> img;img->SetDimensions(128,128,1);img->AllocateScalars(VTK_UNSIGNED_CHAR,3);
 for(int y=0;y<128;++y)for(int x=0;x<128;++x){
  const bool dark=((x/16+y/16)%2)==0;
  auto* pixel=static_cast<unsigned char*>(img->GetScalarPointer(x,y,0));
  pixel[0]=dark?30:224;pixel[1]=dark?109:232;pixel[2]=dark?167:238;
 }
 auto t=vtkSmartPointer<vtkTexture>::New();t->SetInputData(img);t->InterpolateOn();t->RepeatOn();t->UseSRGBColorSpaceOn();return t;
}
static Actor actorFrom(vtkAlgorithmOutput*port,const std::array<double,3>&color){
 vtkNew<vtkPolyDataMapper> mapper;mapper->SetInputConnection(port);mapper->ScalarVisibilityOff();
 Actor a=Actor::New();a->SetMapper(mapper);a->GetProperty()->SetColor(color[0],color[1],color[2]);return a;
}
static vtkSmartPointer<vtkPolyData> readMesh(const QString&file){
 vtkNew<vtkOBJReader> reader;QByteArray bytes=QFile::encodeName(file);reader->SetFileName(bytes.constData());reader->Update();
 if(reader->GetOutput()->GetNumberOfPolys()==0)return nullptr;
 auto copy=vtkSmartPointer<vtkPolyData>::New();copy->DeepCopy(reader->GetOutput());return copy;
}
static Actor objActor(const QString&file,const std::array<double,3>&color){
 auto p=readMesh(file);if(!p)return nullptr;
 vtkNew<vtkTransform> transform;transform->Scale(4.205,1.80,1.55);
 vtkNew<vtkTransformFilter> transformed;transformed->SetInputData(p);transformed->SetTransform(transform);
 vtkNew<vtkPolyDataNormals> normals;normals->SetInputConnection(transformed->GetOutputPort());
 normals->ConsistencyOn();normals->AutoOrientNormalsOn();normals->SplittingOff();
 return actorFrom(normals->GetOutputPort(),color);
}
static Actor box(double lx,double ly,double lz,double x,double y,double z,const std::array<double,3>&c){
 vtkNew<vtkCubeSource> s;s->SetXLength(lx);s->SetYLength(ly);s->SetZLength(lz);
 auto a=actorFrom(s->GetOutputPort(),c);a->SetPosition(x,y,z);return a;
}
static Actor cylinder(double radius,double width,double x,double y,double z,const std::array<double,3>&c){
 vtkNew<vtkCylinderSource> s;s->SetRadius(radius);s->SetHeight(width);s->SetResolution(48);
 auto a=actorFrom(s->GetOutputPort(),c);a->SetPosition(x,y,z);return a;
}
struct Viewport {
 vtkSmartPointer<vtkRenderer> renderer;
 vtkSmartPointer<vtkLight> keyLight,fillLight;
 vtkSmartPointer<vtkTextActor> title;
 std::vector<Actor> modelParts;
 bool tesla=false;
 Actor ground;
};

class GraphicsLabDialog final:public QDialog {
 QVTKOpenGLNativeWidget* vtk_=nullptr;
 vtkSmartPointer<vtkGenericOpenGLRenderWindow> window_;
 std::array<Viewport,2> views_{};
 std::array<RenderStyle,2> styles_{};
 vtkSmartPointer<vtkTexture> checker_;
 QComboBox *demo_=nullptr,*representation_=nullptr,*shading_=nullptr,*material_=nullptr,*preset_=nullptr;
 QCheckBox *texture_=nullptr,*edges_=nullptr,*fxaa_=nullptr,*parallel_=nullptr;
 QDoubleSpinBox *light_=nullptr,*azimuth_=nullptr,*roughness_=nullptr,*metallic_=nullptr,*fov_=nullptr,*opacity_=nullptr;
 QLabel *summary_=nullptr,*uvNote_=nullptr,*geometryInfo_=nullptr;
 GraphicsLabApplyCallback drivingApply_;
 GraphicsLabPaintCallback paintApply_;
 const Config* cityVehicle_;
 QColor initialPaint_,defaultPaint_;
 double initialMetallic_,initialRoughness_;
 QPushButton* paintButton_=nullptr;
 QComboBox *colors_=nullptr,*finish_=nullptr;
 std::array<std::vector<Actor>,2> paintParts_;
  bool loading_=false;
 QString carBody_,carCabin_;

 void draw(){if(window_&&isVisible())window_->Render();}
 void setCameraDefaults(){
  for(auto&v:views_){auto*camera=v.renderer->GetActiveCamera();camera->SetFocalPoint(2.08,0,0.75);
   camera->SetPosition(7.4,-8.2,4.3);camera->SetViewUp(0,0,1);camera->SetViewAngle(42);
   camera->SetClippingRange(.05,80);camera->SetParallelScale(3.6);}
 }
 void syncCamera(){
  auto*src=views_[0].renderer->GetActiveCamera();auto*dst=views_[1].renderer->GetActiveCamera();
  dst->SetPosition(src->GetPosition());dst->SetFocalPoint(src->GetFocalPoint());
  dst->SetViewUp(src->GetViewUp());dst->SetParallelScale(src->GetParallelScale());
  dst->SetViewAngle(src->GetViewAngle());dst->SetClippingRange(src->GetClippingRange());
  // The projection mode is intentionally independent for comparison.
  dst->SetParallelProjection(styles_[1].parallel?1:0);dst->OrthogonalizeViewUp();draw();
 }
 void construct(int side){
  auto&v=views_[side];v.tesla=false;v.modelParts.clear();v.renderer->RemoveAllViewProps();
  auto& paintParts=paintParts_[side];paintParts.clear();
  const int demo=demo_->currentIndex();
  auto add=[&](Actor a){if(a){v.renderer->AddActor(a);v.modelParts.push_back(a);}};
  if(demo==0){
   auto addPaint=[&](Actor a){if(a)paintParts.push_back(a);add(a);};
   const auto tesla=cityVehicle_?CityRender::buildTeslaEgo(*cityVehicle_,false,false):std::vector<CityRender::TeslaEgoPart>{};
   if(!tesla.empty()){
    v.tesla=true;
    for(const auto& part:tesla){
     part.actor->SetPosition(part.x,part.y,part.z);
     if(part.paint)addPaint(part.actor);else add(part.actor);
    }
   }else{
   addPaint(objActor(carBody_,{.18,.42,.74}));add(objActor(carCabin_,{.17,.25,.34}));
   addPaint(box(4.205*.26,1.80*.73,.028,4.205*.60,0,1.55*.965,{.18,.42,.74}));
   for(int i=0;i<4;++i){
    bool front=i<2;double x=front?.835:3.435,y=(i%2==0?1:-1)*.787;
    add(cylinder(.326,.205,x,y,.326,{.11,.13,.16}));
    double outside=y+(y>0?.115:-.115);
    add(cylinder(.225,.025,x,outside,.326,{.71,.74,.79}));
   }
   }
  }else if(demo==1){
   // vtkTexturedSphereSource provides real UV texture coordinates.
   vtkNew<vtkTexturedSphereSource> sphere;sphere->SetRadius(1.25);sphere->SetThetaResolution(64);sphere->SetPhiResolution(48);
   auto a=actorFrom(sphere->GetOutputPort(),{.88,.9,.94});a->SetPosition(2.08,0,1.45);add(a);
  }else{
   // A primitive with sharply defined planar faces is useful for flat/smooth shading comparisons.
   vtkNew<vtkCubeSource> cube;cube->SetXLength(2.4);cube->SetYLength(2.4);cube->SetZLength(2.4);
   auto a=actorFrom(cube->GetOutputPort(),{.42,.68,.87});a->SetPosition(2.08,0,1.28);add(a);
  }
  vtkNew<vtkPlaneSource> surface;surface->SetOrigin(-.5,-3,0);surface->SetPoint1(5.4,-3,0);
  surface->SetPoint2(-.5,3,0);surface->Update();
  auto* uv=surface->GetOutput()->GetPointData()->GetTCoords();
  if(uv){for(vtkIdType i=0;i<uv->GetNumberOfTuples();++i){auto t=uv->GetTuple(i);uv->SetTuple2(i,t[0]*2.5,t[1]*2.5);}uv->Modified();}
  v.ground=actorFrom(surface->GetOutputPort(),{.34,.38,.42});v.ground->PickableOff();v.renderer->AddActor(v.ground);
  vtkNew<vtkTextActor> title;title->SetPosition(14,14);title->GetTextProperty()->SetFontSize(18);
  title->GetTextProperty()->SetColor(.95,.97,1);title->GetTextProperty()->SetBackgroundColor(.09,.13,.19);
  title->GetTextProperty()->SetBackgroundOpacity(.75);
  title->SetInput(side==0?"A | REFERENCE":"B | EXPERIMENT");title->PickableOff();v.title=title;
  v.renderer->AddViewProp(title);
 }
 void apply(int side){
  const auto&s=styles_[side];auto&v=views_[side];
  v.renderer->SetUseFXAA(s.fxaa?1:0);
  auto* cam=v.renderer->GetActiveCamera();cam->SetParallelProjection(s.parallel?1:0);cam->SetViewAngle(s.viewAngle);
  const double radians=s.azimuth*3.141592653589793/180.0;
  v.keyLight->SetPosition(2.08+12*std::cos(radians),12*std::sin(radians),11);
  v.keyLight->SetIntensity(s.lightIntensity);
  v.fillLight->SetIntensity(s.lightIntensity*.25);
  for(auto&a:v.modelParts){
   auto*p=a->GetProperty();
   if(s.representation==1)p->SetRepresentationToWireframe();
   else if(s.representation==2){p->SetRepresentationToPoints();p->SetPointSize(4);}
   else p->SetRepresentationToSurface();
   p->SetEdgeVisibility(s.edges&&s.representation==0?1:0);
   p->SetEdgeColor(.08,.12,.18);p->SetLineWidth(1.3);
   if(s.shading==0)p->SetInterpolationToFlat();
   else if(s.material==1)p->SetInterpolationToPBR();
   else p->SetInterpolationToPhong();
   p->SetAmbient(.15);p->SetDiffuse(.78);p->SetSpecular(.42);p->SetSpecularPower(28);
   p->SetRoughness(s.roughness);p->SetMetallic(s.metallic);p->SetOpacity(s.opacity);
   // Built-in SUV OBJ files lack vt records. Texture only the UV test sphere.
   const bool uvTest=s.checker&&demo_->currentIndex()==1;
   if(s.material==1&&s.shading!=0){
    p->SetBaseColorTexture(uvTest?checker_.GetPointer():nullptr);
    a->SetTexture(nullptr);
   }else{
    p->SetBaseColorTexture(nullptr);
    a->SetTexture(uvTest?checker_.GetPointer():nullptr);
   }
  }
  const auto color=s.paint.isValid()?s.paint:defaultPaint_;
  for(auto& part:paintParts_[side]){
   auto* property=part->GetProperty();
   property->SetColor(color.redF(),color.greenF(),color.blueF());
   if(s.material==0){
    property->SetSpecular(.65*(1.-s.roughness));
    property->SetSpecularPower(5.+70.*(1.-s.roughness));
   }
  }
  v.ground->SetTexture(s.checker?checker_.GetPointer():nullptr);
  v.ground->GetProperty()->SetColor(s.checker?1.:.34,s.checker?1.:.38,s.checker?1.:.42);
  v.renderer->ResetCameraClippingRange();
 }
 void updateGeometryInfo(){
   if(!geometryInfo_)return;
   if(demo_->currentIndex()==0){
     if(views_[0].tesla){
      vtkIdType points=0,polygons=0;
      for(const auto& actor:views_[0].modelParts){
       auto* mapper=vtkPolyDataMapper::SafeDownCast(actor->GetMapper());
       if(!mapper)continue;
       mapper->Update();
       if(auto* mesh=mapper->GetInput()){
        points+=mesh->GetNumberOfPoints();
        polygons+=mesh->GetNumberOfPolys();
       }
      }
      geometryInfo_->setText(QString("Tesla Model 3: %1 VTK points / %2 polygon faces (%3 parts including wheels)")
       .arg(points).arg(polygons).arg(views_[0].modelParts.size()));
      return;
     }
     auto body=readMesh(carBody_);auto cabin=readMesh(carCabin_);
     if(body&&cabin)geometryInfo_->setText(QString("SUV: %1 vertices / %2 polygon faces (body + cabin OBJ; before wheel primitives)")
       .arg(body->GetNumberOfPoints()+cabin->GetNumberOfPoints()).arg(body->GetNumberOfPolys()+cabin->GetNumberOfPolys()));
     else geometryInfo_->setText("SUV OBJ files unavailable: fallback primitives displayed where available.");
   }else if(demo_->currentIndex()==1){vtkNew<vtkTexturedSphereSource> s;s->SetThetaResolution(64);s->SetPhiResolution(48);s->Update();
     geometryInfo_->setText(QString("UV sphere: %1 vertices / %2 polygon faces (UV-generated procedural mesh)")
       .arg(s->GetOutput()->GetNumberOfPoints()).arg(s->GetOutput()->GetNumberOfPolys()));
   }else geometryInfo_->setText("Cube: 6 quad faces / 24 face vertices (procedural primitive)");
  }
 void refreshAll(){apply(0);apply(1);updateGeometryInfo();summary_->setText(QString("A: %1 / %2 / %3     |     B: %4 / %5 / %6")
  .arg(styles_[0].representation==0?"Surface":styles_[0].representation==1?"Wireframe":"Points")
  .arg(styles_[0].shading==0?"Flat":"Smooth")
  .arg(styles_[0].material==0?"Phong":"PBR")
  .arg(styles_[1].representation==0?"Surface":styles_[1].representation==1?"Wireframe":"Points")
  .arg(styles_[1].shading==0?"Flat":"Smooth")
  .arg(styles_[1].material==0?"Phong":"PBR"));
  uvNote_->setText(demo_->currentIndex()==0?
   "Drag to compare the paint from different angles.":
   "UV coordinates: checkerboard is mapped onto the object and ground (on B when enabled).");
  draw();
 }
 void populate(){
  loading_=true;auto&s=styles_[1];
  const auto color=s.paint.isValid()?s.paint:defaultPaint_;
  paintButton_->setText(s.paint.isValid()?s.paint.name().toUpper():"Default color");
  QPixmap swatch(18,18);swatch.fill(color);paintButton_->setIcon(QIcon(swatch));
  const int colorIndex=colors_->findData(s.paint.isValid()?s.paint.name():QString());
  colors_->setCurrentIndex(colorIndex<0?colors_->count()-1:colorIndex);
  finish_->setCurrentIndex(0);
  for(size_t i=0;i<paintFinishes.size();++i)
   if(std::abs(s.metallic-paintFinishes[i].metallic)<.001&&std::abs(s.roughness-paintFinishes[i].roughness)<.001)
    finish_->setCurrentIndex(static_cast<int>(i)+1);
  representation_->setCurrentIndex(s.representation);shading_->setCurrentIndex(s.shading);material_->setCurrentIndex(s.material);
  texture_->setChecked(s.checker);edges_->setChecked(s.edges);fxaa_->setChecked(s.fxaa);parallel_->setChecked(s.parallel);
  light_->setValue(s.lightIntensity);azimuth_->setValue(s.azimuth);roughness_->setValue(s.roughness);
  metallic_->setValue(s.metallic);fov_->setValue(s.viewAngle);opacity_->setValue(s.opacity);
  loading_=false;refreshAll();
 }
 void pull(){
  if(loading_)return;auto&s=styles_[1];s.representation=representation_->currentIndex();
  s.shading=shading_->currentIndex();s.material=material_->currentIndex();s.checker=texture_->isChecked();
  s.edges=edges_->isChecked();s.fxaa=fxaa_->isChecked();s.parallel=parallel_->isChecked();
  s.lightIntensity=light_->value();s.azimuth=azimuth_->value();s.roughness=roughness_->value();
  s.metallic=metallic_->value();s.viewAngle=fov_->value();s.opacity=opacity_->value();refreshAll();
 }
 void setPreset(int n){
  // Side A is a stable baseline; side B demonstrates one isolated graphics technique.
  const auto paint=styles_[1].paint;
  styles_[0]=RenderStyle{};styles_[0].paint=initialPaint_;styles_[1]=styles_[0];
  styles_[1].paint=paint;
  if(n==0){styles_[0].representation=1;styles_[1].representation=0;}
  if(n==1){styles_[0].shading=0;styles_[1].shading=1;}
  if(n==2){styles_[0].material=0;styles_[1].material=1;styles_[1].metallic=.65;styles_[1].roughness=.25;}
  if(n==3){styles_[0].checker=false;styles_[1].checker=true;demo_->setCurrentIndex(1);}
  if(n==4){styles_[0].parallel=false;styles_[1].parallel=true;}
  if(n==5){styles_[0].lightIntensity=.35;styles_[1].lightIntensity=1.7;styles_[1].azimuth=35;}
  if(n==6){styles_[0].fxaa=false;styles_[1].fxaa=true;styles_[0].representation=styles_[1].representation=1;}
  if(n==7){styles_[0].representation=styles_[1].representation=0;styles_[0].edges=false;styles_[1].edges=true;}
  for(int i=0;i<2;++i)construct(i);
  setCameraDefaults();populate();
 }
 void savePreset(){
  const QString filename=QFileDialog::getSaveFileName(this,"Save Graphics Lab settings",QString(),"Graphics Lab (*.graphicslab.json)");
  if(filename.isEmpty())return;QString path=filename.endsWith(".json",Qt::CaseInsensitive)?filename:filename+".graphicslab.json";
  QJsonObject o;o["format"]="scc.graphicslab.v1";o["demo"]=demo_->currentIndex();o["reference"]=toJson(styles_[0]);o["experiment"]=toJson(styles_[1]);
  QSaveFile f(path);auto bytes=QJsonDocument(o).toJson(QJsonDocument::Indented);
  if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit()){
   QMessageBox::warning(this,"Save failed","Unable to write graphics lab settings.");return;}
  QMessageBox::information(this,"Saved","Graphics settings saved. Camera position is not part of this preset.");
 }
 void loadPreset(){
  auto filename=QFileDialog::getOpenFileName(this,"Load Graphics Lab settings",QString(),"Graphics Lab (*.json)");if(filename.isEmpty())return;
  QFile f(filename);if(!f.open(QIODevice::ReadOnly)||f.size()>1024*1024){QMessageBox::warning(this,"Load failed","Cannot read settings (max 1 MiB).");return;}
  QJsonParseError err;auto doc=QJsonDocument::fromJson(f.readAll(),&err);
  if(err.error!=QJsonParseError::NoError||!doc.isObject()||doc.object().value("format").toString()!="scc.graphicslab.v1"){
   QMessageBox::warning(this,"Load failed","Unsupported or invalid Graphics Lab settings.");return;}
  const auto o=doc.object();if(!o.value("reference").isObject()||!o.value("experiment").isObject()){
   QMessageBox::warning(this,"Load failed","Missing comparison settings.");return;}
  demo_->setCurrentIndex(std::clamp(o.value("demo").toInt(),0,2));styles_[0]=fromJson(o.value("reference").toObject());
  styles_[1]=fromJson(o.value("experiment").toObject());
  for(int i=0;i<2;++i)construct(i);setCameraDefaults();populate();
 }
 void screenshot(){
  auto filename=QFileDialog::getSaveFileName(this,"Export A/B comparison screenshot",QString("graphics_lab.png"),"PNG image (*.png)");
  if(filename.isEmpty())return;if(!filename.endsWith(".png",Qt::CaseInsensitive))filename+=".png";
  window_->Render();vtkNew<vtkWindowToImageFilter> image;image->SetInput(window_);image->ReadFrontBufferOff();image->Update();
  vtkNew<vtkPNGWriter> png;QByteArray name=QFile::encodeName(filename);png->SetFileName(name.constData());png->SetInputConnection(image->GetOutputPort());png->Write();
  if(!QFileInfo(filename).isFile()||QFileInfo(filename).size()<100){QMessageBox::warning(this,"Export failed","PNG could not be written.");}
 }
 public:
 explicit GraphicsLabDialog(QWidget*parent,GraphicsLabApplyCallback apply,GraphicsLabPaintCallback paintApply,
  QColor paint,double metallic,double roughness,const Config* cityVehicle)
  :QDialog(parent),drivingApply_(std::move(apply)),paintApply_(std::move(paintApply)),
   cityVehicle_(cityVehicle),initialPaint_(paint),defaultPaint_(cityVehicle?QColor("#f5f5f5"):QColor("#1a61b3")),
   initialMetallic_(metallic),initialRoughness_(roughness){
  setWindowTitle("Graphics Lab | Vehicle Appearance");resize(1520,850);setMinimumSize(1000,610);
  setAttribute(Qt::WA_DeleteOnClose,false);
  const QString a=QCoreApplication::applicationDirPath()+"/assets/";
  const QString src=QString::fromUtf8(SCC_GRAPHICS_ASSET_DIR)+"/";
  carBody_=QFileInfo(a+"suv_body.obj").isFile()?a+"suv_body.obj":src+"suv_body.obj";
  carCabin_=QFileInfo(a+"suv_cabin.obj").isFile()?a+"suv_cabin.obj":src+"suv_cabin.obj";
  checker_=makeChecker();
  auto*root=new QVBoxLayout(this);root->setSpacing(7);
  auto*header=new QHBoxLayout;auto*title=new QLabel("VTK GRAPHICS LAB  /  A·B RENDERING COMPARISON",this);
  title->setStyleSheet("font-weight:700;font-size:15px;");header->addWidget(title,1);
  auto*resetCam=new QPushButton("Reset cameras",this);header->addWidget(resetCam);
  auto*syncCam=new QPushButton("Copy A camera to B",this);header->addWidget(syncCam);
  auto*shot=new QPushButton("Export PNG",this);header->addWidget(shot);root->addLayout(header);
  auto*middle=new QHBoxLayout;root->addLayout(middle,1);
  auto*viewer=new QWidget(this);auto*vl=new QVBoxLayout(viewer);vl->setContentsMargins(0,0,0,0);
  auto*caption=new QLabel("REFERENCE (A)                                                     EXPERIMENT (B)",viewer);
  caption->setAlignment(Qt::AlignCenter);caption->setStyleSheet("font-weight:700;color:#3b536c;");vl->addWidget(caption);
  vtk_=new QVTKOpenGLNativeWidget(viewer);vtk_->setMinimumSize(640,440);vl->addWidget(vtk_,1);
  summary_=new QLabel(viewer);summary_->setWordWrap(true);vl->addWidget(summary_);
  geometryInfo_=new QLabel(viewer);geometryInfo_->setStyleSheet("font-weight:600;color:#314a65;");vl->addWidget(geometryInfo_);
  uvNote_=new QLabel(viewer);uvNote_->setWordWrap(true);uvNote_->setStyleSheet("color:#57697d;");vl->addWidget(uvNote_);
  auto*interaction=new QLabel("Mouse: left drag rotate  |  middle drag pan  |  wheel zoom. A and B have independent cameras; use Copy A camera to B to align.",viewer);
  interaction->setWordWrap(true);vl->addWidget(interaction);
  middle->addWidget(viewer,1);
  auto*settings=new QWidget(this);auto*sl=new QVBoxLayout(settings);
  auto*paintGroup=new QGroupBox("Your car",settings);auto*paintForm=new QFormLayout(paintGroup);
  auto*colors=colors_=new QComboBox(paintGroup);
  colors->addItem("Model default",QString());
  for(const auto& entry:std::array<std::pair<const char*,const char*>,7>{{
   {"White","#f5f5f5"},{"Black","#202124"},{"Silver","#a7adb4"},{"Red","#ba252e"},
   {"Blue","#2459a5"},{"Green","#276250"},{"Custom...","custom"}}}){
   QPixmap chip(16,16);
   if(QColor(entry.second).isValid()){
    chip.fill(QColor(entry.second));colors->addItem(QIcon(chip),entry.first,entry.second);
   }else colors->addItem(entry.first,entry.second);
  }
  paintButton_=new QPushButton(paintGroup);
  paintForm->addRow("Body color",colors);paintForm->addRow("Current",paintButton_);
  auto*finish=finish_=new QComboBox(paintGroup);
  finish->addItem("Choose a finish");
  for(const auto& choice:paintFinishes)finish->addItem(choice.name);
  paintForm->addRow("Paint finish",finish);
  auto*applyPaintButton=new QPushButton("Apply to my car",paintGroup);
  applyPaintButton->setEnabled(bool(paintApply_));paintForm->addRow(applyPaintButton);
  sl->addWidget(paintGroup);
  auto*advanced=new QCheckBox("Advanced rendering",settings);sl->addWidget(advanced);
  auto*advancedSettings=new QWidget(settings);sl->addWidget(advancedSettings);
  auto*advancedLayout=new QVBoxLayout(advancedSettings);
  auto*demoGroup=new QGroupBox("Demo object",advancedSettings);auto*dl=new QVBoxLayout(demoGroup);
  demo_=new QComboBox(demoGroup);demo_->addItems({cityVehicle_?"Tesla Model 3":"SUV","UV sphere (texture mapping)","Cube (faces and normals)"});dl->addWidget(demo_);advancedLayout->addWidget(demoGroup);
  auto*prGroup=new QGroupBox("2  Comparison preset",settings);auto*pl=new QVBoxLayout(prGroup);
  preset_=new QComboBox(prGroup);preset_->addItems({"Wireframe vs Surface","Flat vs Smooth shading","Phong vs PBR material","UV texture OFF / ON","Perspective vs Orthographic","Dim vs Bright lighting","FXAA OFF / ON (wireframe)","Hidden edges vs edges"});pl->addWidget(preset_);
  auto*applyPreset=new QPushButton("Apply comparison preset",prGroup);pl->addWidget(applyPreset);advancedLayout->addWidget(prGroup);
  auto*expGroup=new QGroupBox("3  Experiment B settings",settings);auto*form=new QFormLayout(expGroup);
  representation_=new QComboBox;representation_->addItems({"Surface","Wireframe","Points"});form->addRow("Geometry",representation_);
  shading_=new QComboBox;shading_->addItems({"Flat","Smooth"});form->addRow("Interpolation",shading_);
  material_=new QComboBox;material_->addItems({"Phong","PBR (direct light)"});form->addRow("Material",material_);
  texture_=new QCheckBox("UV checker texture");form->addRow(texture_);
  edges_=new QCheckBox("Show mesh edges");form->addRow(edges_);
  fxaa_=new QCheckBox("FXAA (edge smoothing)");form->addRow(fxaa_);
  parallel_=new QCheckBox("Orthographic projection");form->addRow(parallel_);
  auto number=[&](double lo,double hi,double step,int decimals){auto*w=new QDoubleSpinBox(expGroup);w->setRange(lo,hi);w->setSingleStep(step);w->setDecimals(decimals);return w;};
  light_=number(.05,3,.1,2);form->addRow("Key light intensity",light_);
  azimuth_=number(-180,180,10,0);form->addRow("Light azimuth (deg)",azimuth_);
  roughness_=number(.05,1,.05,2);form->addRow("PBR roughness",roughness_);
  metallic_=number(0,1,.05,2);form->addRow("PBR metallic",metallic_);
  fov_=number(15,100,5,0);form->addRow("Perspective FOV (deg)",fov_);
  opacity_=number(.2,1,.1,2);form->addRow("Object opacity",opacity_);
  advancedLayout->addWidget(expGroup);
  auto*base=new QPushButton("Use B settings as new A reference",settings);advancedLayout->addWidget(base);
  auto*toDriving=new QPushButton("Apply B material / lights to Driving View",settings);
  toDriving->setToolTip("Apply representation, PBR, opacity, edges, roughness, metallic, key light and FXAA. Lab checker/UV sphere are not applied to the car.");
  toDriving->setEnabled(bool(drivingApply_));advancedLayout->addWidget(toDriving);
  auto*save=new QPushButton("Save A/B preset JSON...",settings);advancedLayout->addWidget(save);
  auto*load=new QPushButton("Load A/B preset JSON...",settings);advancedLayout->addWidget(load);
  auto*close=new QPushButton("Close Graphics Lab",settings);sl->addWidget(close);sl->addStretch();
  auto*scroll=new QScrollArea(this);scroll->setWidgetResizable(true);scroll->setFixedWidth(335);
  scroll->setWidget(settings);middle->addWidget(scroll);
  advancedSettings->hide();
  connect(advanced,&QCheckBox::toggled,advancedSettings,&QWidget::setVisible);

  window_=vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();vtk_->setRenderWindow(window_);
  for(int i=0;i<2;++i){
   auto&v=views_[i];v.renderer=vtkSmartPointer<vtkRenderer>::New();
   v.renderer->SetViewport(i==0?0.:.5,0.,i==0?.5:1.,1.);
   v.renderer->GradientBackgroundOn();v.renderer->SetBackground(.11,.16,.23);v.renderer->SetBackground2(.31,.42,.55);
   v.renderer->AutomaticLightCreationOff();
   v.keyLight=vtkSmartPointer<vtkLight>::New();v.keyLight->SetLightTypeToSceneLight();v.keyLight->SetFocalPoint(2.08,0,.75);
   v.renderer->AddLight(v.keyLight);
   v.fillLight=vtkSmartPointer<vtkLight>::New();v.fillLight->SetLightTypeToSceneLight();v.fillLight->SetPosition(-6,7,6);
   v.fillLight->SetColor(.7,.83,1);v.fillLight->SetFocalPoint(2.08,0,.75);
   v.renderer->AddLight(v.fillLight);
   window_->AddRenderer(v.renderer);
  }
  vtkNew<vtkInteractorStyleTrackballCamera> style;window_->GetInteractor()->SetInteractorStyle(style);
  connect(resetCam,&QPushButton::clicked,this,[this]{setCameraDefaults();refreshAll();});
  connect(syncCam,&QPushButton::clicked,this,[this]{syncCamera();});
  connect(shot,&QPushButton::clicked,this,[this]{screenshot();});
  connect(close,&QPushButton::clicked,this,&QDialog::accept);
  auto chooseColor=[this]{
   const auto current=styles_[1].paint.isValid()?styles_[1].paint:defaultPaint_;
   const auto selected=QColorDialog::getColor(current,this,"Choose body color");
   if(selected.isValid())styles_[1].paint=selected;
   populate();
  };
  connect(paintButton_,&QPushButton::clicked,this,chooseColor);
  connect(colors,&QComboBox::activated,this,[this,colors,chooseColor](int index){
   const auto value=colors->itemData(index).toString();
   if(value=="custom"){chooseColor();return;}
   styles_[1].paint=QColor(value);populate();
  });
  connect(finish,&QComboBox::activated,this,[this](int index){
   if(index==0)return;
   const auto& choice=paintFinishes[index-1];
   styles_[1].metallic=choice.metallic;styles_[1].roughness=choice.roughness;
   styles_[1].material=1;styles_[1].shading=1;populate();
  });
  connect(applyPaintButton,&QPushButton::clicked,this,[this]{
   const auto& style=styles_[1];
   paintApply_(style.paint,style.metallic,style.roughness);
   accept();
  });
  connect(applyPreset,&QPushButton::clicked,this,[this]{setPreset(preset_->currentIndex());});
  connect(demo_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{
   if(loading_)return;for(int i=0;i<2;++i)construct(i);refreshAll();});
  connect(base,&QPushButton::clicked,this,[this]{styles_[0]=styles_[1];refreshAll();});
  connect(toDriving,&QPushButton::clicked,this,[this]{
   if(!drivingApply_)return;auto&s=styles_[1];GraphicsLabDrivingStyle style;
   style.representation=s.representation;style.pbr=s.material==1;style.edges=s.edges;style.fxaa=s.fxaa;
   style.metallic=s.metallic;style.roughness=s.roughness;style.opacity=s.opacity;
   style.keyLight=s.lightIntensity;style.azimuth=s.azimuth;drivingApply_(style);
   QMessageBox::information(this,"Applied to Driving View","Car geometry, PBR material and lighting settings have been sent to the active driving scene. Vehicle dynamics are unchanged.");
  });
  connect(save,&QPushButton::clicked,this,[this]{savePreset();});
  connect(load,&QPushButton::clicked,this,[this]{loadPreset();});
  for(auto*c:{representation_,shading_,material_})connect(c,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{pull();});
  for(auto*c:{texture_,edges_,fxaa_,parallel_})connect(c,&QCheckBox::toggled,this,[this]{pull();});
  for(auto*n:{light_,azimuth_,roughness_,metallic_,fov_,opacity_})connect(n,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this]{pull();});
  for(auto& style:styles_){
   style.paint=initialPaint_;style.metallic=initialMetallic_;style.roughness=initialRoughness_;
   style.material=1;
  }
  for(int i=0;i<2;++i)construct(i);
  setCameraDefaults();populate();
  QTimer::singleShot(0,this,[this]{draw();});
 }
 ~GraphicsLabDialog()override{if(window_&&window_->GetInteractor())window_->GetInteractor()->SetInteractorStyle(nullptr);}
};
} // anonymous namespace

void openGraphicsLab(QWidget*parent,GraphicsLabApplyCallback applyToDriving,GraphicsLabPaintCallback applyPaint,
 QColor paint,double metallic,double roughness,const Config* cityVehicle){
 GraphicsLabDialog d(parent,std::move(applyToDriving),std::move(applyPaint),paint,metallic,roughness,cityVehicle);
 d.exec();
}
} // namespace scc
