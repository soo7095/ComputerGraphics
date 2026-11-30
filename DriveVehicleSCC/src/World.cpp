#include "World.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <vtkActor.h>
#include <vtkAlgorithmOutput.h>
#include <vtkSmartPointer.h>
#include <vtkCubeSource.h>
#include <vtkHDRReader.h>
#include <vtkImageData.h>
#include <vtkDataArray.h>
#include <vtkJPEGReader.h>
#include <vtkLight.h>
#include <vtkNew.h>
#include <vtkPNGReader.h>
#include <vtkPlaneSource.h>
#include <vtkPoints.h>
#include <vtkCellArray.h>
#include <vtkFloatArray.h>
#include <vtkPointData.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkPolyDataNormals.h>
#include <vtkPolyDataTangents.h>
#include <vtkTriangleFilter.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkSkybox.h>
#include <vtkTexture.h>
#include <vtkXMLPolyDataReader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
namespace scc {
namespace {
static constexpr double kPi=3.14159265358979323846;
using Actor=vtkSmartPointer<vtkActor>;
static QString baseDir(){
 QString p=QDir(QCoreApplication::applicationDirPath()).filePath("assets/world");
 if(QFileInfo::exists(QDir(p).filePath("asphalt_color.jpg")))return p;
#ifdef SCC_GRAPHICS_ASSET_DIR
 return QDir(QString::fromUtf8(SCC_GRAPHICS_ASSET_DIR)).filePath("world");
#else
 return p;
#endif
}
static QString asset(const QString&name){return QDir(baseDir()).filePath(name);}
static QJsonObject json(const WorldSettings&s){QJsonObject o;
 o["format"]="scc.world.v1";o["enabled"]=s.enabled;o["terrain"]=s.terrain;o["trees"]=s.trees;
 o["barriers"]=s.barriers;o["skybox"]=s.skybox;o["imageBasedLighting"]=s.imageBasedLighting;
 o["treesPerSide"]=s.treesPerSide;o["terrainWidth"]=s.terrainWidth;
 o["terrainRelief"]=s.terrainRelief;o["roadShoulder"]=s.roadShoulder;
 o["treeOffset"]=s.treeOffset;o["worldBrightness"]=s.worldBrightness;
 return o;}
static WorldSettings parse(const QJsonObject&o){WorldSettings s;
 auto b=[&](const char*k,bool d){return o.value(k).isBool()?o.value(k).toBool():d;};
 auto v=[&](const char*k,double d,double lo,double hi){return std::clamp(o.value(k).isDouble()?o.value(k).toDouble():d,lo,hi);};
 s.enabled=b("enabled",true);s.terrain=b("terrain",true);s.trees=b("trees",true);
 s.barriers=b("barriers",true);s.skybox=b("skybox",false);s.imageBasedLighting=b("imageBasedLighting",false);
 s.treesPerSide=int(v("treesPerSide",7,0,32));s.terrainWidth=v("terrainWidth",43.,15.,150.);
 s.terrainRelief=v("terrainRelief",1.1,0,4);s.roadShoulder=v("roadShoulder",1.25,.1,4.);
 s.treeOffset=v("treeOffset",12.5,7,45);s.worldBrightness=v("worldBrightness",1.,.2,2.5);return s;
}
static vtkSmartPointer<vtkTexture> texFile(const QString&filename,bool srgb=true){
 auto file=asset(filename);if(!QFileInfo(file).isReadable())return nullptr;
 vtkSmartPointer<vtkTexture> tx=vtkSmartPointer<vtkTexture>::New();
 QByteArray path=QFile::encodeName(file);
 if(filename.endsWith(".png",Qt::CaseInsensitive)){
  vtkNew<vtkPNGReader> reader;reader->SetFileName(path.constData());tx->SetInputConnection(reader->GetOutputPort());
 }else{
  vtkNew<vtkJPEGReader> reader;reader->SetFileName(path.constData());tx->SetInputConnection(reader->GetOutputPort());
 }
 tx->InterpolateOn();tx->RepeatOn();if(srgb)tx->UseSRGBColorSpaceOn();return tx;
}
static Actor actor(vtkPolyData*pd){vtkNew<vtkPolyDataMapper> mapper;mapper->SetInputData(pd);mapper->ScalarVisibilityOff();Actor a=Actor::New();a->SetMapper(mapper);a->PickableOff();return a;}
static Actor source(vtkAlgorithmOutput*port){vtkNew<vtkPolyDataMapper> m;m->SetInputConnection(port);m->ScalarVisibilityOff();Actor a=Actor::New();a->SetMapper(m);a->PickableOff();return a;}
static void attach(vtkRenderer*main,vtkRenderer*front,vtkActor*a){if(!a)return;main->AddActor(a);if(front)front->AddActor(a);}
static void paint(vtkActor*a,vtkTexture*t,bool pbr,const std::array<double,3>&c,double rough=.82){
 auto*p=a->GetProperty();p->SetColor(c[0],c[1],c[2]);
 if(pbr){p->SetInterpolationToPBR();p->SetMetallic(0.);p->SetRoughness(rough);
  if(t)p->SetBaseColorTexture(t);}
 else{p->SetInterpolationToPhong();p->SetAmbient(.28);p->SetDiffuse(.72);p->SetSpecular(.08);
  if(t)a->SetTexture(t);}
}
static void pbrMaps(vtkActor*actor,const QString&prefix,bool pbr){
 if(!pbr||!actor)return;
 auto normal=texFile(prefix+"_normal.png",false);
 auto orm=texFile(prefix+"_orm.png",false);
 if(normal){actor->GetProperty()->SetNormalTexture(normal);actor->GetProperty()->SetNormalScale(.55);}
 if(orm)actor->GetProperty()->SetORMTexture(orm);
}
static Actor plane(double L,double y0,double y1,double z,double tileX,double tileY){
 vtkNew<vtkPlaneSource> p;p->SetOrigin(-L,y0,z);p->SetPoint1(0,y0,z);p->SetPoint2(-L,y1,z);p->Update();
 auto* uv=p->GetOutput()->GetPointData()->GetTCoords();
 if(uv)for(vtkIdType i=0;i<uv->GetNumberOfTuples();++i){auto*t=uv->GetTuple(i);uv->SetTuple2(i,t[0]*L/tileX,t[1]*std::abs(y1-y0)/tileY);  }vtkNew<vtkTriangleFilter> tris;tris->SetInputConnection(p->GetOutputPort());
 vtkNew<vtkPolyDataTangents> tangents;tangents->SetInputConnection(tris->GetOutputPort());
 tangents->Update();return source(tangents->GetOutputPort());
}
static Actor cube(double lx,double ly,double lz,double x,double y,double z,const std::array<double,3>&rgb){
 vtkNew<vtkCubeSource> g;g->SetXLength(lx);g->SetYLength(ly);g->SetZLength(lz);
 Actor a=source(g->GetOutputPort());a->SetPosition(x,y,z);paint(a,nullptr,false,rgb);return a;
}
static double relief(double x,double y,double w,double amplitude){
 // Road is flat (longitudinal physics) and grass gradually rises beyond the shoulders.
 double away=std::clamp((std::abs(y)-w*.5-2.0)/18.,0.,1.);
 const double signal=.72+.35*std::sin(x*.026+y*.041)+.28*std::sin(x*.071-y*.023);
 return -.025+away*amplitude*signal;
}
static Actor grassTerrain(double length,double roadWidth,double width,double reliefAmplitude){
 const int xs=102,ys=38;vtkNew<vtkPoints> pts;vtkNew<vtkCellArray> tris;
 vtkNew<vtkFloatArray> uv;uv->SetNumberOfComponents(2);uv->SetName("TCoords");
 for(int x=0;x<=xs;++x){double px=-length*x/xs;
  for(int y=0;y<=ys;++y){double py=-width+2*width*y/ys;
   pts->InsertNextPoint(px,py,relief(px,py,roadWidth,reliefAmplitude));
   uv->InsertNextTuple2(-px/7.,py/7.);
  }
 }
 for(int x=0;x<xs;++x)for(int y=0;y<ys;++y){vtkIdType a=x*(ys+1)+y,b=a+ys+1;
  vtkIdType v0[3]={a,b,a+1},v1[3]={a+1,b,b+1};tris->InsertNextCell(3,v0);tris->InsertNextCell(3,v1);
 }
 vtkNew<vtkPolyData> pd;pd->SetPoints(pts);pd->SetPolys(tris);pd->GetPointData()->SetTCoords(uv);
 vtkNew<vtkPolyDataNormals> normal;normal->SetInputData(pd);normal->SplittingOff();normal->ConsistencyOn();normal->AutoOrientNormalsOn();normal->Update();
 vtkNew<vtkPolyDataTangents> tangents;tangents->SetInputConnection(normal->GetOutputPort());
 tangents->Update();return actor(tangents->GetOutput());
}
// A simple reusable cross-section, not an imported Blender mesh: the downloaded
// concrete_barrier *.blend is not a supported native VTK asset. Real user texture is used.
static Actor jerseyBarrier(double length){
 vtkNew<vtkPoints> pts;vtkNew<vtkCellArray> tris;vtkNew<vtkFloatArray> uv;
 uv->SetNumberOfComponents(2);uv->SetName("TCoords");
 constexpr int n=7;
 const double ys[n]={-.26,-.24,-.18,-.12,.12,.18,.26};
 const double zs[n]={0.,.18,.37,.76,.76,.37,0.};
 for(int row=0;row<2;++row)for(int k=0;k<n;++k){pts->InsertNextPoint(row?-length:0.,ys[k],zs[k]);uv->InsertNextTuple2(row?length/2.2:0.,(zs[k]+.1)/.8);}
 for(int k=0;k<n-1;++k){vtkIdType a=k,b=k+1,c=k+n,d=k+n+1;
  vtkIdType v0[3]={a,c,b},v1[3]={b,c,d};tris->InsertNextCell(3,v0);tris->InsertNextCell(3,v1);}
 vtkNew<vtkPolyData> pd;pd->SetPoints(pts);pd->SetPolys(tris);pd->GetPointData()->SetTCoords(uv);
 vtkNew<vtkPolyDataNormals> normal;normal->SetInputData(pd);normal->SplittingOff();normal->Update();
 vtkNew<vtkPolyDataTangents> tangents;tangents->SetInputConnection(normal->GetOutputPort());
 tangents->Update();return actor(tangents->GetOutput());
}
struct TreePart {vtkSmartPointer<vtkPolyDataMapper> mapper;vtkSmartPointer<vtkTexture> texture;};
static std::vector<TreePart> treeParts(){
 std::vector<TreePart> out;auto bark=texFile("tree_bark.jpg"),leaves=texFile("tree_foliage.png");
 for(int i=0;i<4;++i){auto path=asset(QString("pine_a_part%1.vtp").arg(i));if(!QFileInfo(path).isReadable())continue;
  vtkNew<vtkXMLPolyDataReader> rd;auto bytes=QFile::encodeName(path);rd->SetFileName(bytes.constData());rd->Update();
  if(rd->GetOutput()->GetNumberOfPolys()<3)continue;
  vtkNew<vtkPolyDataMapper> mapper;mapper->SetInputConnection(rd->GetOutputPort());mapper->ScalarVisibilityOff();
  out.push_back({mapper,i==2?leaves:bark});}
 return out;
}
static void addTrees(vtkRenderer*main,vtkRenderer*front,double length,const WorldSettings&s,bool pbr){
 auto parts=treeParts();if(parts.empty())return;
 const double spacing=length/(std::max(2,s.treesPerSide)+.5);
 for(int side=-1;side<=1;side+=2)for(int i=0;i<s.treesPerSide;++i){
  double x=-8-(i+.5+(side>0?.33:0))*spacing;
  double y=side*(s.treeOffset+1.5*std::sin(i*1.93+side));
  const double scale=.39+.065*(.5+.5*std::sin(i*3.7+side)); // ~8-10m tall
  for(size_t j=0;j<parts.size();++j){Actor a=Actor::New();a->SetMapper(parts[j].mapper);a->PickableOff();
   a->SetScale(scale,scale,scale);a->SetPosition(x,y,relief(x,y,3.5,s.terrainRelief));
   a->SetOrientation(0,0,(i*67+side*17)%360);
   paint(a,parts[j].texture,false,{1,1,1},.94);
   if(j==2){a->GetProperty()->BackfaceCullingOff();}
   attach(main,front,a);
  }
 }
}
static void sky(vtkRenderer*ren,bool useSkybox,bool ibl){
 if(ibl){
  auto hdr=asset("rural_sky_1k.hdr");
  if(QFileInfo(hdr).isReadable()){
   vtkNew<vtkHDRReader> reader;auto bytes=QFile::encodeName(hdr);reader->SetFileName(bytes.constData());
   vtkNew<vtkTexture> env;env->SetInputConnection(reader->GetOutputPort());
   env->SetColorModeToDirectScalars();env->MipmapOn();env->InterpolateOn();
   ren->SetEnvironmentTexture(env,false);ren->UseImageBasedLightingOn();
  }
 }
 if(useSkybox){
  // Preview panorama is tone mapped LDR. Direct display of unconstrained HDR
  // values as a sky background overexposes in some graphics drivers.
  auto tex=texFile("rural_sky_1k.jpg",true);
  if(tex){vtkNew<vtkSkybox> box;box->SetTexture(tex);box->SetProjectionToSphere();box->SetFloorPlane(0,0,1,0);box->SetFloorRight(1,0,0);
   box->PickableOff();ren->AddActor(box);}
 }
}

} // namespace
WorldSettings WorldSettings::load(){QSettings q("KMU","DriveVehicleSCC");
 auto bytes=q.value("World/v09").toByteArray();auto doc=QJsonDocument::fromJson(bytes);
 return doc.isObject()?parse(doc.object()):WorldSettings{};
}
void WorldSettings::save()const{QSettings q("KMU","DriveVehicleSCC");q.setValue("World/v09",QJsonDocument(json(*this)).toJson(QJsonDocument::Compact));}
bool WorldSettings::loadFile(const QString&path,QString*error){QFile f(path);
 if(!f.open(QIODevice::ReadOnly)||f.size()>1024*1024){if(error)*error="Cannot open world file (max 1 MB).";return false;}
 QJsonParseError e;auto doc=QJsonDocument::fromJson(f.readAll(),&e);
 if(e.error!=QJsonParseError::NoError||!doc.isObject()||doc.object().value("format")!="scc.world.v1"){
  if(error)*error="Invalid .sccworld (expected scc.world.v1).";return false;}
 *this=parse(doc.object());return true;
}
bool WorldSettings::saveFile(const QString&path,QString*error)const{QSaveFile f(path);auto bytes=QJsonDocument(json(*this)).toJson(QJsonDocument::Indented);
 if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit()){
  if(error)*error="Could not save world file.";return false;}return true;
}
void World::addSky(vtkRenderer*r,bool box,bool ibl){r->SetEnvironmentUp(0,0,1);r->SetEnvironmentRight(1,0,0);sky(r,box,ibl);}
void World::addCitySky(vtkRenderer*r,int mode,bool ibl,double gain){
 r->SetEnvironmentUp(0,0,1);r->SetEnvironmentRight(1,0,0);
 // Linear HDR radiance for lighting; display JPEG already encoded to sRGB.
 if(ibl){auto path=asset(mode==1?"rural_sky_1k.hdr":mode==3?"../city/external/sky.hdr":"daylight_synthetic.hdr");if(!QFileInfo(path).isReadable())path=asset("daylight_synthetic.hdr");if(QFileInfo(path).isReadable()){
  vtkNew<vtkHDRReader> reader;reader->SetFileName(QFile::encodeName(path).constData());reader->Update();
  vtkNew<vtkImageData> image;image->DeepCopy(reader->GetOutput());auto* scalars=image->GetPointData()->GetScalars();
  if(scalars&&scalars->GetNumberOfComponents()==3&&gain>0){
   // HDR panoramas use different absolute exposure scales. Calibrate the
   // lighting input against its 90th percentile without changing the skybox.
   const auto tuples=scalars->GetNumberOfTuples();
   std::vector<double> luma;
   const auto stride=std::max<vtkIdType>(1,tuples/8192);
   for(vtkIdType i=0;i<tuples;i+=stride){
    const double value=.2126*scalars->GetComponent(i,0)+.7152*scalars->GetComponent(i,1)+.0722*scalars->GetComponent(i,2);
    if(std::isfinite(value)&&value>0)luma.push_back(value);
   }
   if(!luma.empty()){
    const auto percentile=luma.begin()+luma.size()*9/10;
    std::nth_element(luma.begin(),percentile,luma.end());
    const double scale=gain/std::max(.001,*percentile);
    for(vtkIdType i=0;i<tuples;++i){
     double rgb[3];scalars->GetTuple(i,rgb);
     for(auto& value:rgb)value=std::isfinite(value)?std::max(0.,value)*scale:0.;
     const double peak=std::max({rgb[0],rgb[1],rgb[2],8.*gain});
     if(peak>8.*gain)for(auto& value:rgb)value*=8.*gain/peak;
     scalars->SetTuple(i,rgb);
    }
    scalars->Modified();
   vtkNew<vtkTexture> env;env->SetInputData(image);env->SetColorModeToDirectScalars();env->UseSRGBColorSpaceOff();env->InterpolateOn();env->MipmapOn();r->SetEnvironmentTexture(env,false);r->UseImageBasedLightingOn();}
  }
 }}
 if(mode!=2){auto tex=texFile(mode==1?"rural_sky_1k.jpg":mode==3?"../city/external/sky.jpg":"daylight_synthetic.jpg",false);if(!tex)tex=texFile("daylight_synthetic.jpg",false);if(tex){vtkNew<vtkSkybox> box;box->SetTexture(tex);box->SetProjectionToSphere();box->SetFloorPlane(0,0,1,0);box->SetFloorRight(1,0,0);box->GammaCorrectOff();box->PickableOff();r->AddActor(box);}}
}
bool World::bundledAssetsAvailable(){return QFileInfo(asset("asphalt_color.jpg")).isReadable();}
void World::add(vtkRenderer*main,vtkRenderer*front,double length,double width,
 const WorldSettings&s,bool textures,bool pbr,bool environment){
 if(!main||!s.enabled)return;
 auto asphalt=textures?texFile("asphalt_color.jpg"):nullptr;
 auto grass=textures?texFile("grass_color.jpg"):nullptr;
 auto concrete=textures?texFile("barrier_color.jpg"):nullptr;
 if(s.terrain){auto ground=grassTerrain(length+22,width,s.terrainWidth,s.terrainRelief);
  paint(ground,grass,pbr,{textures?1.:.24,textures?1.:.42,textures?1.:.21},.96);
  if(textures)pbrMaps(ground,"grass",pbr);attach(main,front,ground);}
 else{auto ground=plane(length+12,-24,24,-.07,8,8);
  paint(ground,grass,pbr,{textures?1.:.24,textures?1.:.42,textures?1.:.21});
  if(textures)pbrMaps(ground,"grass",pbr);attach(main,front,ground);}
 const double half=width*.5;
 auto surface=plane(length,-half,half,.031,5.5,4.0);
 paint(surface,asphalt,pbr,{textures?1.:.28,textures?1.:.30,textures?1.:.32},.97);
 if(textures)pbrMaps(surface,"asphalt",pbr);attach(main,front,surface);
 for(int side:{-1,1}){
  double y0=side*half,y1=side*(half+s.roadShoulder);
  auto shoulder=plane(length,std::min(y0,y1),std::max(y0,y1),.024,5.5,4.0);
  paint(shoulder,asphalt,pbr,{textures?.88:.26,textures?.88:.28,textures?.88:.30});
  if(textures)pbrMaps(shoulder,"asphalt",pbr);attach(main,front,shoulder);
  auto edge=cube(length,.09,.012,-length/2,side*(half-.12),.043,{.93,.91,.80});attach(main,front,edge);
  // Short orange marker reflectors: repeated transforms are a deliberate graphics demo.
  for(int i=1;i<int(length/25);++i){auto m=cube(.28,.13,.024,-i*25.,side*(half+.32),.047,{1.,.68,.17});attach(main,front,m);}
 }
 if(environment){
  if(s.barriers){
   // One shared, tiled mesh per roadside instead of ~150 draw calls.
   auto tmpl=jerseyBarrier(length-8);
   for(int side:{-1,1}){
    Actor b=Actor::New();b->SetMapper(tmpl->GetMapper());b->PickableOff();
    b->SetPosition(-4,side*(half+s.roadShoulder+.72),.05);
    paint(b,concrete,pbr,{textures?1.:.61,textures?1.:.63,textures?1.:.64},.91);
    if(textures)pbrMaps(b,"barrier",pbr);attach(main,front,b);
    for(double x=24;x<length-3;x+=24){
     auto marker=cube(.16,.60,.045,-x,side*(half+s.roadShoulder+.72),.79,{1.,.76,.19});
     attach(main,front,marker);
    }
   }
  }
  if(s.trees)addTrees(main,front,length,s,pbr);
 }
 // Use HDR skybox on main viewport only; inset can use a faster gradient.
 sky(main,s.skybox,s.imageBasedLighting);
}
}
