#include "CityRender.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <vtkActor.h>
#include <vtkAppendPolyData.h>
#include <vtkCubeSource.h>
#include <vtkCylinderSource.h>
#include <vtkJPEGReader.h>
#include <vtkPNGReader.h>
#include <vtkPlaneSource.h>
#include <vtkPointData.h>
#include <vtkDataArray.h>
#include <vtkTriangleFilter.h>
#include <vtkPolyDataTangents.h>
#include <algorithm>
#include <fstream>
#include <vtkNew.h>
#include <vtkOBJReader.h>
#include <vtkPolyDataNormals.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkReverseSense.h>
#include <vtkSphereSource.h>
#include <vtkTexture.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkXMLPolyDataReader.h>
#include <map>
#include <sstream>
#include <tuple>
#include <iostream>
namespace scc {
namespace {
using Actor=vtkSmartPointer<vtkActor>;using Mesh=vtkSmartPointer<vtkPolyData>;using Mapper=vtkSmartPointer<vtkPolyDataMapper>;using Color=std::array<double,3>;
QString assetDir(){auto local=QCoreApplication::applicationDirPath()+"/assets/city";if(QFileInfo::exists(local+"/manifest.txt"))return local;return QString::fromUtf8(SCC_GRAPHICS_ASSET_DIR)+"/city";}
Mesh cube(double x,double y,double z){vtkNew<vtkCubeSource> s;s->SetXLength(x);s->SetYLength(y);s->SetZLength(z);s->Update();return s->GetOutput();}
Mesh suv(const QString& file,bool cabin){vtkNew<vtkOBJReader> r;r->SetFileName(file.toUtf8().constData());r->Update();if(!r->GetOutput()->GetNumberOfPoints())return cabin?cube(2.2,1.58,.57):cube(4.2,1.78,.73);vtkNew<vtkTransform> t;t->Translate(-2.1,0,0);t->Scale(4.2,1.78,1.55);vtkNew<vtkTransformPolyDataFilter> f;f->SetInputData(r->GetOutput());f->SetTransform(t);vtkNew<vtkPolyDataNormals> n;n->SetInputConnection(f->GetOutputPort());n->ConsistencyOn();n->AutoOrientNormalsOn();n->Update();return n->GetOutput();}
Mesh wheels(){vtkNew<vtkCylinderSource> s;s->SetRadius(.31);s->SetHeight(.22);s->SetResolution(24);s->Update();return s->GetOutput();}
Mesh ground(double x,double y){vtkNew<vtkPlaneSource> p;p->SetOrigin(-x/2,-y/2,0);p->SetPoint1(x/2,-y/2,0);p->SetPoint2(-x/2,y/2,0);p->Update();auto*uv=p->GetOutput()->GetPointData()->GetTCoords();for(vtkIdType i=0;i<uv->GetNumberOfTuples();++i){auto a=uv->GetTuple(i);uv->SetTuple2(i,a[0]*x/3,a[1]*y/3);}uv->Modified();return p->GetOutput();}
Mesh sphere(double r){vtkNew<vtkSphereSource> s;s->SetRadius(r);s->SetThetaResolution(12);s->SetPhiResolution(10);s->Update();return s->GetOutput();}
Mesh cylinder(double r,double h){vtkNew<vtkCylinderSource> s;s->SetRadius(r);s->SetHeight(h);s->SetResolution(10);s->Update();vtkNew<vtkTransform> t;t->RotateX(90);vtkNew<vtkTransformPolyDataFilter> f;f->SetTransform(t);f->SetInputData(s->GetOutput());f->Update();return f->GetOutput();}
Mapper mapper(Mesh m){auto p=Mapper::New();p->SetInputData(m);p->ScalarVisibilityOff();return p;}
Actor actor(Mapper m,Color c){auto a=Actor::New();a->SetMapper(m);a->GetProperty()->SetColor(c[0],c[1],c[2]);a->GetProperty()->SetInterpolationToPhong();a->GetProperty()->SetAmbient(.30);a->GetProperty()->SetDiffuse(.70);a->PickableOff();return a;}
struct Material {std::string normal="-",orm="-";double metal=0,rough=.82;};
struct Part {Mesh mesh;std::string texture;Color color;Material mat;Mesh lod;};
using Key=std::tuple<std::string,double,double,double,std::string,std::string,double,double,int,int>;

// Source units are metres, X forward, Y left. City VTK coordinates reflect X.
constexpr double teslaFront=2.4251;
constexpr double teslaGround=-.008;
constexpr double teslaScale=CityTraffic::carLength/(teslaFront+2.3667);
constexpr double teslaWheelRadius=.37;
constexpr std::array<std::array<double,3>,4> teslaPivots{{
 {1.61824,.833414,.368155},{1.61824,-.833414,.368155},
 {-1.386405,.833414,.368160},{-1.386405,-.833414,.368156}}};
constexpr std::array<const char*,8> bodyFiles{{"Back_Position.vtp","Front_Position.vtp","Low_Beam.vtp",
 "Section1.vtp","Section2.vtp","Section3.vtp","Section4.vtp","Section5.vtp"}};
constexpr std::array<const char*,4> wheelFiles{{"Wheel_Front_Left_0.vtp","Wheel_Front_Right_0.vtp",
 "Wheel_Rear_Left_0.vtp","Wheel_Rear_Right_0.vtp"}};
constexpr Color teslaColors[]={{.42,.035,.025},{.82,.83,.86},{.72,.75,.80},
 {.26,.29,.33},{.85,.85,.85},{.09,.09,.10},{.075,.11,.15},{.65,.06,.05}};

Mapper teslaMesh(const QString& folder,const char* file,
                 double sx=teslaScale,double sy=teslaScale,double sz=teslaScale){
 const auto path=folder+file;
 if(!QFileInfo(path).isFile())return {};
 vtkNew<vtkXMLPolyDataReader> reader;
 reader->SetFileName(path.toUtf8().constData());
 reader->Update();
 if(!reader->GetOutput()->GetNumberOfPolys())return {};
 vtkNew<vtkTransform> axes;
 axes->Scale(-sx,sy,sz);
 vtkNew<vtkTransformPolyDataFilter> transform;
 transform->SetTransform(axes);
 transform->SetInputConnection(reader->GetOutputPort());
 vtkNew<vtkReverseSense> winding;
 winding->SetInputConnection(transform->GetOutputPort());
 winding->ReverseCellsOn();
 winding->ReverseNormalsOff();
 winding->Update();
 return mapper(winding->GetOutput());
}

struct TrafficModel {
 std::vector<std::pair<QString,Mapper>> body;
 std::array<Mapper,4> wheels;
 std::array<std::array<double,3>,4> pivots;
 double front=0,ground=0,radius=0,scale=1;
};

TrafficModel loadTrafficModel(const QString& folder){
 QFile descriptor(folder+"model.json");
 if(!descriptor.open(QIODevice::ReadOnly))return {};
 const auto model=QJsonDocument::fromJson(descriptor.readAll()).object();
 const auto bounds=model.value("bounds_m").toArray();
 const auto wheels=model.value("wheels").toArray();
 if(bounds.size()!=2||wheels.size()!=4)return {};
 const auto lower=bounds[0].toArray(),upper=bounds[1].toArray();
 if(lower.size()!=3||upper.size()!=3)return {};
 TrafficModel result;
 result.front=upper[0].toDouble();
 result.ground=lower[2].toDouble();
 result.radius=model.value("wheel_radius_m").toDouble();
 const double length=result.front-lower[0].toDouble();
 if(length<=0||result.radius<=0)return {};
 result.scale=CityTraffic::carLength/length;
 auto mesh=[&](const QString& name){
  return teslaMesh(folder,name.toUtf8().constData(),result.scale,result.scale,result.scale);
 };
 for(const auto* name:{"Brake","Paint","Glass","Trim"}){
  auto part=mesh(QString(name)+".vtp");
  if(part)result.body.emplace_back(name,part);
 }
 if(result.body.empty())return {};
 for(int i=0;i<wheels.size();++i){
  const auto offset=wheels[i].toObject().value("pivot_m").toArray();
  if(offset.size()!=3)return {};
  for(int axis=0;axis<3;++axis)result.pivots[i][axis]=offset[axis].toDouble();
  const QString name=QString::fromLatin1(wheelFiles[i]).chopped(6)+".vtp";
  result.wheels[i]=mesh(name);
  if(!result.wheels[i])return {};
 }
 return result;
}

}
std::vector<CityRender::TeslaEgoPart> CityRender::buildTeslaEgo(const Config& c,bool textures,bool pbr){
 const auto folder=assetDir()+"/carla/tesla_model3/";
 const double length=c.d("vehicle.length"),radius=c.d("tire.radius");
 const double sx=length/(teslaFront+2.3667);
 const double sy=c.d("vehicle.width")/(2*1.0817);
 const double sz=c.d("vehicle.height")/(1.4797-teslaGround);
 vtkSmartPointer<vtkTexture> plate;
 const auto platePath=folder+"Textures/T_LicensePlate_d.png";
 if(textures&&QFileInfo(platePath).isFile()){
  vtkNew<vtkPNGReader> image;
  image->SetFileName(platePath.toUtf8().constData());
  plate=vtkSmartPointer<vtkTexture>::New();
  plate->SetInputConnection(image->GetOutputPort());
  plate->InterpolateOn();
  plate->SetUseSRGBColorSpace(pbr);
 }
 std::vector<TeslaEgoPart> parts;
 for(size_t i=0;i<bodyFiles.size();++i){
  auto mesh=teslaMesh(folder,bodyFiles[i],sx,sy,sz);
  if(!mesh)return {};
  const bool paint=i==7;
  auto a=actor(mesh,paint?Color{.96,.96,.96}:teslaColors[i]);
  a->PickableOn();
  auto* prop=a->GetProperty();
  if(pbr){prop->SetInterpolationToPBR();prop->SetRoughness(.42);}
  if(i==4&&plate){if(pbr)prop->SetBaseColorTexture(plate);else a->SetTexture(plate);}
  parts.push_back({a,teslaFront*sx,0,-teslaGround*sz,-1,i==0,paint});
 }
 for(size_t i=0;i<wheelFiles.size();++i){
  const double radialScale=radius/.37613;
  auto mesh=teslaMesh(folder,wheelFiles[i],radialScale,c.d("tire.width")/.24699,radialScale);
  if(!mesh)return {};
  auto a=actor(mesh,{.16,.16,.17});
  a->PickableOn();
  const bool front=i<2;
  const double x=length-c.d(front?"vehicle.front_axle_x":"vehicle.rear_axle_x");
  const double y=(i%2==0?1:-1)*c.d(front?"vehicle.track_front":"vehicle.track_rear")*.5;
  parts.push_back({a,x,y,radius,static_cast<int>(i)});
 }
 return parts;
}

void CityRender::build(vtkRenderer* main,vtkRenderer* front,const CityDocument& doc,bool textures,bool pbr,int detail,bool skyline){
 staticActors_.clear();cars_.clear();carlaCars_.clear();auto both=[&](Actor a){main->AddActor(a);front->AddActor(a);return a;};auto root=assetDir();
 static std::map<std::string,std::vector<Part>> lib;static QString loadedRoot;std::map<Key,vtkSmartPointer<vtkAppendPolyData>> batches;
 if(loadedRoot!=root||lib.empty()){lib.clear();loadedRoot=root;
 std::map<std::string,Material> materials;{std::ifstream f((root+"/materials.txt").toStdString());std::string line;while(std::getline(f,line)){if(line.empty()||line[0]=='#')continue;std::istringstream ss(line);std::string file;Material m;if(ss>>file>>m.normal>>m.orm>>m.metal>>m.rough)materials[file]=m;}}
 std::ifstream manifest((root+"/manifest.txt").toStdString());std::string line;while(std::getline(manifest,line)){if(line.empty()||line[0]=='#')continue;std::istringstream row(line);std::string name,file,tex;Color color{};if(!(row>>name>>file>>tex>>color[0]>>color[1]>>color[2]))continue;vtkNew<vtkXMLPolyDataReader> r;r->SetFileName((root+"/"+QString::fromStdString(file)).toUtf8().constData());r->Update();if(r->GetOutput()->GetNumberOfPoints()){
  Mesh lod;
  if(file.rfind("carla/town10hd/",0)==0){
   const auto path=root+"/"+QString::fromStdString(file.substr(0,file.size()-4))+"_lod.vtp";
   if(QFileInfo(path).isFile()){
    vtkNew<vtkXMLPolyDataReader> simplified;
    simplified->SetFileName(path.toUtf8().constData());
    simplified->Update();
    if(simplified->GetOutput()->GetNumberOfPolys())lod=simplified->GetOutput();
   }
  }
  lib[name].push_back({r->GetOutput(),tex,color,materials[file],lod});
 }}}
 auto batch=[&](Mesh mesh,const std::string& tex,Color c,double x,double y,double z,double yaw=0,double sx=1,double sy=1,double sz=1,Material mat={}){vtkNew<vtkTransform> t;t->Translate(-x,y,z);t->RotateZ(-yaw);t->Scale(sx,sy,sz);vtkNew<vtkTransformPolyDataFilter> f;f->SetInputData(mesh);f->SetTransform(t);f->Update();// Spatial batches let the renderer reject off-screen blocks independently. Large surfaces stay whole.
 int cx=detail==0?0:int(std::floor(x/75.)),cy=detail==0?0:int(std::floor(y/75.));
 Key key{tex,c[0],c[1],c[2],mat.normal,mat.orm,mat.metal,mat.rough,cx,cy};auto& b=batches[key];if(!b)b=vtkSmartPointer<vtkAppendPolyData>::New();b->AddInputData(f->GetOutput());};
 auto box=[&](double x,double y,double z,double lx,double ly,double lz,Color c){batch(cube(lx,ly,lz),"-",c,x,y,z);};
 const Color asphalt={.21,.23,.25},grass={.25,.37,.22},white={.94,.94,.89},yellow={.95,.75,.14},metal={.22,.25,.27};
 const bool carlaCorridor=std::any_of(doc.objects.begin(),doc.objects.end(),[](const CityObject& object){
  return object.asset=="Building_CarlaHotel"||object.asset=="Building_CarlaBlock";
 });
 const std::string carlaRoad="carla/town10hd/textures/Asphalt";
 const bool carlaRoadReady=QFileInfo(root+"/"+QString::fromStdString(carlaRoad+"_color.png")).isFile()&&
  QFileInfo(root+"/"+QString::fromStdString(carlaRoad+"_normal.png")).isFile()&&
  QFileInfo(root+"/"+QString::fromStdString(carlaRoad+"_orm.png")).isFile();
 auto surface=[&](double x,double y,double z,double lx,double ly,const std::string&name,Color color,bool imported=false){std::string prefix="../world/"+name;if(name=="asphalt"&&QFileInfo::exists(root+"/external/asphalt_color.jpg")&&QFileInfo::exists(root+"/external/asphalt_normal.png")&&QFileInfo::exists(root+"/external/asphalt_orm.png"))prefix="external/asphalt";if(imported)prefix=carlaRoad;Material m{prefix+"_normal.png",prefix+"_orm.png",0,1};batch(ground(lx,ly),textures?prefix+(imported?"_color.png":"_color.jpg"):"-",textures?Color{1,1,1}:color,x,y,z,0,1,1,1,textures?m:Material{});};
 surface(150,2,-.04,330,270,"grass",grass);if(skyline){surface(150,2,-.09,1000,1000,"grass",grass); // non-drivable, render-only outskirts
 for(int i=0;i<15;++i)for(int j=0;j<13;++j){double x=-130+i*40.,y=-238+j*40.;if(x>-65&&x<365&&y>-175&&y<175)continue;if((i*11+j*7)%5==0)continue;x+=((i*13+j*7)%9)-4.;y+=((i*5+j*11)%9)-4.;double h=12.+(i*17+j*13)%39;Color c{.42+(i%3)*.025,.49+(j%3)*.025,.55+((i+j)%3)*.025};box(x,y,h*.5,17.+(i%4)*3.,16.+(j%4)*3.,h,c);if((i+j)%3==0)box(x,y,h+1.2,9.,9.,2.4,c);}}for(double cy:doc.layout.y){if(carlaCorridor&&carlaRoadReady&&cy==doc.layout.y[1]){surface(12.5,cy,0,25,7,"asphalt",asphalt);surface(75,cy,0,100,7,"asphalt",asphalt,true);surface(212.5,cy,0,175,7,"asphalt",asphalt);}else surface(150,cy,0,300,7,"asphalt",asphalt);for(double x=4;x<=296;x+=8){bool clear=true;for(double j:doc.layout.x)if(std::abs(x-j)<9)clear=false;if(clear){box(x,cy,.012,4,.12,.018,yellow);for(int side:{-1,1})box(x,cy+side*3.30,.012,8,.085,.012,white);}}for(double cx:doc.layout.x){for(int side:{-1,1}){box(cx+side*6.5,cy+side*1.75,.02,.16,3.3,.015,white);for(int k=0;k<6;++k)box(cx+side*4.8,cy-2.9+k*1.15,.019,.9,.55,.012,white);}}}
 for(double cx:doc.layout.x){for(auto seg:std::array<std::array<double,2>,4>{{{{-120,doc.layout.y[0]-3.5}},{{doc.layout.y[0]+3.5,doc.layout.y[1]-3.5}},{{doc.layout.y[1]+3.5,doc.layout.y[2]-3.5}},{{doc.layout.y[2]+3.5,125}}}})surface(cx,(seg[0]+seg[1])/2,0,7,seg[1]-seg[0],"asphalt",asphalt);for(double y=-116;y<=121;y+=8){bool clear=true;for(double j:doc.layout.y)if(std::abs(y-j)<9)clear=false;if(clear){box(cx,y,.012,.12,4,.018,yellow);for(int side:{-1,1})box(cx+side*3.30,y,.012,.085,8,.012,white);}}for(double cy:doc.layout.y)for(int side:{-1,1}){box(cx-side*1.75,cy+side*6.5,.02,3.3,.16,.015,white);for(int k=0;k<6;++k)box(cx-2.9+k*1.15,cy+side*4.8,.019,.55,.9,.012,white);}}
 auto treeTrunk=cylinder(.22,2.4),treeTop=sphere(1),lampPole=cylinder(.095,5),lampHead=cube(.65,.3,.2),benchSeat=cube(1.65,.46,.13),benchLeg=cube(.12,.35,.4);
 for(const auto&o:doc.objects){auto put=[&](Mesh m,Color c,double z,double sx=1,double sy=1,double sz=1){batch(m,"-",c,o.x,o.y,o.z+z*o.sz,o.yaw,sx*o.sx,sy*o.sy,sz*o.sz);};if(o.asset=="Tree"&&detail>0&&lib.count("TreeMesh")){for(auto&p:lib["TreeMesh"])batch(p.mesh,textures?p.texture:"-",textures?p.color:Color{.18,.35,.15},o.x,o.y,o.z,o.yaw,o.sx,o.sy,o.sz,textures?p.mat:Material{});}else if(o.asset=="Tree"||(o.asset=="Tree_CarlaPalm"&&(!textures||!lib.count(o.asset)))){put(treeTrunk,{.38,.23,.13},1.2);put(treeTop,{.17,.37,.16},3.4,1.6,1.6,2.0);}else if(o.asset=="Lamp"){put(lampPole,metal,2.5);put(lampHead,{.92,.9,.73},5);}else if(o.asset=="Plaza"){batch(ground(2*o.sx,2*o.sy),textures?"T_Concrete_BaseColor.jpg":"-",textures?Color{.92,.92,.90}:Color{.62,.62,.59},o.x,o.y,o.z+.05*o.sz,o.yaw,1,1,1,Material{"-","-",0,.95}); }else if(o.asset=="Bench"){put(benchSeat,{.49,.28,.13},.48);put(benchLeg,metal,.2,.95,.95,1);}else{auto it=lib.find(o.asset);if(it==lib.end()){put(cube(1,1,1),{.85,.2,.5},.5);continue;}for(auto&p:it->second)batch(detail<2&&p.lod?p.lod:p.mesh,textures?p.texture:"-",p.color,o.x,o.y,o.z,o.yaw,o.sx,o.sy,o.sz,textures?p.mat:Material{"-","-",p.mat.metal,p.mat.rough});}}
 auto js=CityTraffic::junctions(doc.layout);for(size_t j=0;j<js.size();++j){auto p=js[j];for(int h=0;h<2;++h){double x=p.x+(h?5:-5),y=p.y+(h?-5:5);batch(lampPole,"-",metal,x,y,2.5);const auto signal=lib.find("Prop_CarlaSignalHead");if(carlaCorridor&&p.x>=25&&p.x<=125&&p.y==doc.layout.y[1]&&signal!=lib.end()){for(int k=0;k<3;++k)for(const auto& part:signal->second)batch(part.mesh,"-",metal,x,y,4.70-k*.39,h?90:0,1.08,1.08,.88,part.mat);}else box(x,y,4.55,.42,.42,1.25,metal);for(int k=0;k<3;++k){auto a=actor(mapper(sphere(.17)),{.10,.10,.10});a->SetPosition(-(x-(h?.24:0)),y-(h?0:.24),4.94-.39*k);a->GetProperty()->SetAmbient(1);a->GetProperty()->SetDiffuse(0);signals_[j][h][k]=both(a);}}}
 std::map<std::pair<std::string,bool>,vtkSmartPointer<vtkTexture>> texCache;
 auto texture=[&](const std::string& file,bool srgb)->vtkSmartPointer<vtkTexture>{if(file=="-")return nullptr;auto& t=texCache[{file,srgb}];if(t)return t;auto path=root+"/"+QString::fromStdString(file);if(!QFileInfo::exists(path))return nullptr;t=vtkSmartPointer<vtkTexture>::New();if(path.endsWith(".png",Qt::CaseInsensitive)){vtkNew<vtkPNGReader> r;r->SetFileName(path.toUtf8().constData());t->SetInputConnection(r->GetOutputPort());}else{vtkNew<vtkJPEGReader> r;r->SetFileName(path.toUtf8().constData());t->SetInputConnection(r->GetOutputPort());}t->InterpolateOn();t->RepeatOn();t->MipmapOn();t->SetUseSRGBColorSpace(srgb);return t;};
 for(auto&entry:batches){auto& k=entry.first;auto b=entry.second;b->Update();Mesh mesh=b->GetOutput();auto normal=texture(std::get<4>(k),false);if(pbr&&normal&&mesh->GetPointData()->GetNormals()&&mesh->GetPointData()->GetTCoords()){vtkNew<vtkTriangleFilter> tri;tri->SetInputData(mesh);vtkNew<vtkPolyDataTangents> tang; tang->SetInputConnection(tri->GetOutputPort());tang->Update();mesh=tang->GetOutput();}auto a=actor(mapper(mesh),{std::get<1>(k),std::get<2>(k),std::get<3>(k)});auto base=texture(std::get<0>(k),pbr);auto* prop=a->GetProperty();if(pbr){prop->SetInterpolationToPBR();prop->SetMetallic(std::get<6>(k));prop->SetRoughness(std::get<7>(k));if(base)prop->SetBaseColorTexture(base);if(normal&&mesh->GetPointData()->GetTangents()){prop->SetNormalTexture(normal);prop->SetNormalScale(.55);}auto orm=texture(std::get<5>(k),false);if(orm)prop->SetORMTexture(orm);}else if(base)a->SetTexture(base);if(base&&std::get<0>(k)=="carla/town10hd/textures/PalmLeaf_rgba.png")a->ForceTranslucentOn();staticActors_.push_back(both(a));}
 auto body=mapper(suv(root+"/../suv_body.obj",false)),cabin=mapper(suv(root+"/../suv_cabin.obj",true)),wheel=mapper(wheels());auto npcMesh=[&](const char* file,Mapper fallback){vtkNew<vtkXMLPolyDataReader>r;auto path=root+"/"+file;if(!QFileInfo::exists(path))return fallback;r->SetFileName(path.toUtf8().constData());r->Update();return r->GetOutput()->GetNumberOfPoints()?mapper(r->GetOutput()):fallback;};std::array<Mapper,3> bodies{body,npcMesh("NPC_Sedan_body.vtp",body),npcMesh("NPC_Van_body.vtp",body)},cabins{cabin,npcMesh("NPC_Sedan_cabin.vtp",cabin),npcMesh("NPC_Van_cabin.vtp",cabin)};const std::array<Color,8> palette{{{.72,.14,.11},{.12,.26,.69},{.60,.62,.65},{.84,.62,.16},{.18,.52,.38},{.10,.11,.13},{.51,.23,.12},{.36,.20,.43}}};
 const QString teslaFolder=root+"/carla/tesla_model3/";
 std::array<Mapper,8> teslaBody;
 std::array<Mapper,4> teslaWheels;
 for(size_t i=0;i<teslaBody.size();++i)teslaBody[i]=teslaMesh(teslaFolder,bodyFiles[i]);
 for(size_t i=0;i<teslaWheels.size();++i)teslaWheels[i]=teslaMesh(teslaFolder,wheelFiles[i]);
 const auto loaded=[](const auto& meshes){
  return std::all_of(meshes.begin(),meshes.end(),[](const auto& mesh){return mesh!=nullptr;});
 };
 const bool hasTesla=loaded(teslaBody)&&loaded(teslaWheels);
 const auto plate=textures&&hasTesla?texture("carla/tesla_model3/Textures/T_LicensePlate_d.png",pbr):nullptr;
 const auto prius=carlaCorridor?loadTrafficModel(root+"/carla/traffic/prius/"):TrafficModel{};
 const auto patrol=carlaCorridor?loadTrafficModel(root+"/carla/traffic/patrol/"):TrafficModel{};
 for(int i=0;i<doc.trafficCount;++i){
  if(hasTesla&&i%3==0){
   auto& tesla=carlaCars_[i];
   tesla.pivots=teslaPivots;tesla.front=teslaFront;tesla.ground=teslaGround;
   tesla.radius=teslaWheelRadius;tesla.scale=teslaScale;
   for(size_t part=0;part<teslaBody.size();++part){
    auto a=actor(teslaBody[part],part==7?palette[i%palette.size()]:teslaColors[part]);
    auto* prop=a->GetProperty();
    if(pbr){prop->SetInterpolationToPBR();prop->SetMetallic(part==7?.25:0.);prop->SetRoughness(part==7?.26:.42);}
    if(part==4&&plate){if(pbr)prop->SetBaseColorTexture(plate);else a->SetTexture(plate);}
    tesla.body.push_back(both(a));
   }
   tesla.brake=tesla.body.front();
   for(size_t wheelIndex=0;wheelIndex<tesla.wheels.size();++wheelIndex)
    tesla.wheels[wheelIndex]=both(actor(teslaWheels[wheelIndex],{.16,.16,.17}));
   cars_.emplace_back();
   continue;
  }
  const auto& model=i%3==1?prius:patrol;
  if(i%3!=0&&!model.body.empty()){
   auto& car=carlaCars_[i];
   car.pivots=model.pivots;car.front=model.front;car.ground=model.ground;
   car.radius=model.radius;car.scale=model.scale;
   for(const auto& [name,part]:model.body){
    const auto color=name=="Paint"?palette[i%palette.size()]:
      name=="Glass"?Color{.075,.11,.15}:name=="Brake"?Color{.42,.035,.025}:Color{.19,.20,.22};
    auto a=actor(part,color);
    if(pbr){a->GetProperty()->SetInterpolationToPBR();a->GetProperty()->SetRoughness(name=="Paint"?.29:.52);}
    if(name=="Brake")car.brake=a;
    car.body.push_back(both(a));
   }
   for(size_t wheelIndex=0;wheelIndex<car.wheels.size();++wheelIndex)
    car.wheels[wheelIndex]=both(actor(model.wheels[wheelIndex],{.14,.15,.16}));
   cars_.emplace_back();
   continue;
  }
  CarActors a;a.body=both(actor(bodies[i%3],palette[i%palette.size()]));a.cabin=both(actor(cabins[i%3],{.18,.23,.28}));a.brake=both(actor(mapper(cube(.07,1.42,.10)),{.30,.025,.02}));for(auto&w:a.wheels)w=both(actor(wheel,{.075,.08,.09}));if(pbr){for(auto v:{a.body,a.cabin}){v->GetProperty()->SetInterpolationToPBR();v->GetProperty()->SetMetallic(v==a.body?.15:0.);v->GetProperty()->SetRoughness(v==a.body?.29:.16);}}cars_.push_back(a);}update({});
}
void CityRender::update(const CitySnapshot&s){
 for(auto& [id,tesla]:carlaCars_){
  for(auto& part:tesla.body)part->VisibilityOff();
  for(auto& wheel:tesla.wheels)wheel->VisibilityOff();
 }
 for(auto&c:cars_){if(!c.body)continue;c.body->VisibilityOff();c.cabin->VisibilityOff();c.brake->VisibilityOff();for(auto&w:c.wheels)w->VisibilityOff();}for(auto&v:s.cars){if(v.id<0||size_t(v.id)>=cars_.size())continue;if(auto found=carlaCars_.find(v.id);found!=carlaCars_.end()){
  constexpr double degrees=180./3.141592653589793;
  auto& tesla=found->second;
  vtkNew<vtkTransform> base;
  base->Translate(-v.pose.x,v.pose.y,-tesla.ground*tesla.scale);
  base->RotateZ(-v.pose.yaw*degrees);
  base->Translate(tesla.front*tesla.scale,0,0);
  for(auto& part:tesla.body){part->SetUserTransform(base);part->VisibilityOn();}
  if(tesla.brake)tesla.brake->GetProperty()->SetColor(v.accel<-.5?1.:.42,.035,.025);
  for(size_t i=0;i<tesla.wheels.size();++i){
   const auto& pivot=tesla.pivots[i];
   vtkNew<vtkTransform> wheel;
   wheel->DeepCopy(base);
   wheel->Translate(-pivot[0]*tesla.scale,pivot[1]*tesla.scale,pivot[2]*tesla.scale);
   if(i<2)wheel->RotateZ(-v.steer*degrees);
   wheel->RotateY(-std::fmod(v.distance/(tesla.radius*tesla.scale)*degrees,360.));
   tesla.wheels[i]->SetUserTransform(wheel);
   tesla.wheels[i]->VisibilityOn();
  }
  continue;
 }
 auto& a=cars_[v.id];double x=v.pose.x-2.1*std::cos(v.pose.yaw),y=v.pose.y-2.1*std::sin(v.pose.yaw);double yaw=-v.pose.yaw*180/3.141592653589793;for(auto part:{a.body,a.cabin}){part->SetPosition(-x,y,0);part->SetOrientation(0,0,yaw);part->VisibilityOn();}vtkNew<vtkTransform> base;base->Translate(-x,y,0);base->RotateZ(yaw);for(int i=0;i<4;++i){vtkNew<vtkTransform> t;t->DeepCopy(base);t->Translate(i<2?-1.3:1.3,i%2?-.78:.78,.31);if(i<2)t->RotateZ(-v.steer*180/3.141592653589793);t->RotateY(std::fmod(v.distance/.31*180/3.141592653589793,360.));a.wheels[i]->SetUserTransform(t);a.wheels[i]->VisibilityOn();}vtkNew<vtkTransform> brake;brake->DeepCopy(base);brake->Translate(2.07,0,.68);a.brake->SetUserTransform(brake);a.brake->GetProperty()->SetColor(v.accel<-.5?1.:.30,.025,.02);a.brake->VisibilityOn();}for(int j=0;j<9;++j)for(int h=0;h<2;++h){bool green=CityTraffic::green(j,h!=0,s.t),yellow=CityTraffic::yellow(j,h!=0,s.t);const int active=green?2:yellow?1:0;const Color colors[]={{1,.045,.025},{1,.68,.03},{.05,1,.08}};for(int k=0;k<3;++k){auto a=signals_[j][h][k];if(!a)continue;const auto&c=colors[k];double intensity=k==active?1.:.09;a->GetProperty()->SetColor(c[0]*intensity,c[1]*intensity,c[2]*intensity);}}}
}
