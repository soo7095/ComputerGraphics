#include "CityEditView.h"
#include "CityRender.h"
#include <QCoreApplication>
#include <QFileInfo>
#include <QMouseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QTimer>
#include <vtkActor.h>
#include <vtkAppendPolyData.h>
#include <vtkCamera.h>
#include <vtkCellPicker.h>
#include <vtkCubeSource.h>
#include <vtkCylinderSource.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkLineSource.h>
#include <vtkNew.h>
#include <vtkOutlineSource.h>
#include <vtkPointData.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkRenderer.h>
#include <vtkSphereSource.h>
#include <vtkTransform.h>
#include <vtkTransformPolyDataFilter.h>
#include <vtkUnsignedCharArray.h>
#include <vtkXMLPolyDataReader.h>
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>
namespace scc {
QString cityAssetFolder(){auto local=QCoreApplication::applicationDirPath()+"/assets/city";return QFileInfo::exists(local+"/manifest.txt")?local:QString::fromUtf8(SCC_GRAPHICS_ASSET_DIR)+"/city";}
namespace {
using Mesh=vtkSmartPointer<vtkPolyData>;using Actor=vtkSmartPointer<vtkActor>;using Mapper=vtkSmartPointer<vtkPolyDataMapper>;using Color=std::array<double,3>;
Mesh cube(double x,double y,double z,double h){vtkNew<vtkCubeSource>s;s->SetXLength(x);s->SetYLength(y);s->SetZLength(z);s->SetCenter(0,0,h);s->Update();return s->GetOutput();}
Mesh pole(double r,double h){vtkNew<vtkCylinderSource>s;s->SetRadius(r);s->SetHeight(h);s->SetResolution(16);s->Update();vtkNew<vtkTransform>t;t->Translate(0,0,h/2);t->RotateX(90);vtkNew<vtkTransformPolyDataFilter> f;f->SetInputData(s->GetOutput());f->SetTransform(t);f->Update();return f->GetOutput();}
Mapper map(Mesh m,bool colors=false){auto p=Mapper::New();p->SetInputData(m);if(colors){p->SetColorModeToDirectScalars();p->SetScalarModeToUsePointData();p->ScalarVisibilityOn();}else p->ScalarVisibilityOff();return p;}
Actor make(Mapper m,Color c={1,1,1}){auto a=Actor::New();a->SetMapper(m);a->GetProperty()->SetColor(c.data());a->GetProperty()->SetInterpolationToPhong();return a;}
void addColor(vtkAppendPolyData* out,Mesh m,Color c){auto copy=Mesh::New();copy->ShallowCopy(m);vtkNew<vtkUnsignedCharArray> rgb;rgb->SetName("PreviewColor");rgb->SetNumberOfComponents(3);rgb->SetNumberOfTuples(copy->GetNumberOfPoints());unsigned char color[3];for(int i=0;i<3;++i)color[i]=static_cast<unsigned char>(std::clamp(c[i],0.,1.)*255);for(vtkIdType i=0;i<copy->GetNumberOfPoints();++i)rgb->SetTypedTuple(i,color);copy->GetPointData()->SetScalars(rgb);out->AddInputData(copy);}
}
CityEditView::CityEditView(QWidget*p):QVTKOpenGLNativeWidget(p){setMinimumSize(420,330);setAcceptDrops(true);setMouseTracking(true);win_=vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();ren_=vtkSmartPointer<vtkRenderer>::New();scratch_=vtkSmartPointer<vtkRenderer>::New();setRenderWindow(win_);win_->SetMultiSamples(0);win_->AddRenderer(ren_);ren_->SetBackground(.13,.19,.25);ren_->SetBackground2(.42,.57,.68);ren_->GradientBackgroundOn();vtkNew<vtkInteractorStyleTrackballCamera> style;win_->GetInteractor()->SetInteractorStyle(style);loadLibrary();QTimer::singleShot(0,this,[this]{if(built_){overview();renderNow();}});}
CityEditView::~CityEditView()=default;
void CityEditView::loadLibrary(){std::map<std::string,vtkSmartPointer<vtkAppendPolyData>> parts;auto add=[&](std::string n,Mesh m,Color c){auto& a=parts[n];if(!a)a=vtkSmartPointer<vtkAppendPolyData>::New();addColor(a,m,c);};auto root=cityAssetFolder();std::ifstream f((root+"/manifest.txt").toStdString());std::string line;while(std::getline(f,line)){if(line.empty()||line[0]=='#')continue;std::istringstream s(line);std::string n,file,tex;Color c{};if(!(s>>n>>file>>tex>>c[0]>>c[1]>>c[2]))continue;vtkNew<vtkXMLPolyDataReader>r;r->SetFileName((root+"/"+QString::fromStdString(file)).toUtf8().constData());r->Update();if(r->GetOutput()->GetNumberOfPoints())add(n=="TreeMesh"?"Tree":n,r->GetOutput(),n=="TreeMesh"?Color{.27,.46,.22}:c);}
 add("Lamp",pole(.095,5),{.3,.32,.34});add("Lamp",cube(.65,.3,.2,5),{.95,.92,.72});add("Plaza",cube(2,2,.1,0),{.47,.46,.43});add("Bench",cube(1.65,.46,.13,.48),{.49,.28,.13});add("Bench",cube(.12,.35,.4,.2),{.22,.25,.27});for(auto& p:parts){p.second->Update();library_[p.first]=map(p.second->GetOutput(),true);}for(auto& n:CityDocument::assets())if(!library_.count(n))library_[n]=map(cube(1,1,1,.5));}
void CityEditView::rebuildRoads(const CityLayout& l){ren_->RemoveAllViewProps();scratch_->RemoveAllViewProps();roads_=std::make_unique<CityRender>();CityDocument empty;empty.layout=l;empty.trafficCount=0;roads_->build(ren_,scratch_,empty,false,false,0,false);actors_.clear();outline_=nullptr;for(int i=0;i<3;++i){handles_[i]=nullptr;lines_[i]=nullptr;}built_=true;}
void CityEditView::rebuildActors(){for(auto& a:actors_)ren_->RemoveActor(a);actors_.clear();for(auto&o:doc_.objects){auto a=make(library_.at(o.asset));ren_->AddActor(a);actors_.push_back(a);updateActor(int(actors_.size())-1);}}
void CityEditView::updateActor(int i){auto&o=doc_.objects[i];auto&a=actors_[i];a->SetPosition(-o.x,o.y,o.z);a->SetOrientation(0,0,-o.yaw);a->SetScale(o.sx,o.sy,o.sz);}
void CityEditView::sync(const CityDocument& d,int row){bool first=!built_;bool layoutChanged=first||d.layout.x!=doc_.layout.x||d.layout.y!=doc_.layout.y;bool rebuild=layoutChanged||d.objects.size()!=doc_.objects.size();if(!rebuild)for(size_t i=0;i<d.objects.size();++i)if(d.objects[i].asset!=doc_.objects[i].asset){rebuild=true;break;}if(layoutChanged)rebuildRoads(d.layout);auto old=std::move(doc_);doc_=d;selected_=row>=0&&size_t(row)<d.objects.size()?row:-1;if(rebuild)rebuildActors();else for(size_t i=0;i<actors_.size();++i){const auto&a=old.objects[i];const auto&b=d.objects[i];if(a.x!=b.x||a.y!=b.y||a.z!=b.z||a.yaw!=b.yaw||a.sx!=b.sx||a.sy!=b.sy||a.sz!=b.sz)updateActor(int(i));}updateGizmo();if(first)overview();renderNow();}
std::array<double,3> CityEditView::pivot()const{auto b=actors_[selected_]->GetBounds();return {(-doc_.objects[selected_].x),doc_.objects[selected_].y,b[5]+.3};}
double CityEditView::handleLength()const{auto b=actors_[selected_]->GetBounds();return std::clamp(std::max({b[1]-b[0],b[3]-b[2],b[5]-b[4]})*.65,2.,15.);}
std::array<double,3> CityEditView::handleEnd(int axis)const{auto q=pivot();double len=handleLength();if(mode_==EditMode::Scale&&axis<2){double yaw=-doc_.objects[selected_].yaw*3.141592653589793/180.;double vx=axis==0?-len:0,vy=axis==1?len:0;q[0]+=vx*std::cos(yaw)-vy*std::sin(yaw);q[1]+=vx*std::sin(yaw)+vy*std::cos(yaw);}else q[axis]+=axis==0?-len:len;return q;}
void CityEditView::updateGizmo(){for(int i=0;i<3;++i){if(handles_[i])ren_->RemoveActor(handles_[i]);if(lines_[i])ren_->RemoveActor(lines_[i]);handles_[i]=nullptr;lines_[i]=nullptr;}if(outline_)ren_->RemoveActor(outline_);outline_=nullptr;if(selected_<0)return;auto a=actors_[selected_];vtkNew<vtkOutlineSource> out;out->SetBounds(a->GetBounds());out->Update();outline_=make(map(out->GetOutput()),{1,.85,.15});outline_->PickableOff();outline_->GetProperty()->SetLineWidth(2);outline_->GetProperty()->LightingOff();ren_->AddActor(outline_);auto p=pivot();auto len=handleLength();const Color colors[]={{1,.15,.12},{.12,.90,.20},{.12,.55,1}};for(int i=0;i<3;++i){if(mode_==EditMode::Rotate&&i!=2)continue;auto q=handleEnd(i);vtkNew<vtkLineSource> l;l->SetPoint1(p.data());l->SetPoint2(q.data());l->Update();lines_[i]=make(map(l->GetOutput()),colors[i]);lines_[i]->GetProperty()->SetLineWidth(4);lines_[i]->GetProperty()->LightingOff();lines_[i]->PickableOff();ren_->AddActor(lines_[i]);vtkNew<vtkSphereSource> s;s->SetRadius(len*.08);s->SetCenter(q.data());s->Update();handles_[i]=make(map(s->GetOutput()),colors[i]);handles_[i]->PickableOff();handles_[i]->GetProperty()->LightingOff();ren_->AddActor(handles_[i]);}}
QPointF CityEditView::project(double x,double y,double z)const{ren_->SetWorldPoint(x,y,z,1);ren_->WorldToDisplay();auto*d=ren_->GetDisplayPoint();auto*s=win_->GetSize();return {d[0]*width()/std::max(1,s[0]),height()-1-d[1]*height()/std::max(1,s[1])};}
int CityEditView::pick(QPointF p){auto*s=win_->GetSize();vtkNew<vtkCellPicker> picker;picker->SetTolerance(.003);picker->PickFromListOn();for(auto&a:actors_)picker->AddPickList(a);picker->Pick(p.x()*s[0]/std::max(1,width()),(height()-1-p.y())*s[1]/std::max(1,height()),0,ren_);auto*a=picker->GetActor();for(size_t i=0;i<actors_.size();++i)if(actors_[i].GetPointer()==a)return int(i);return -1;}
bool CityEditView::groundPoint(QPointF p,double&x,double&y)const{auto*s=win_->GetSize();double px=p.x()*s[0]/std::max(1,width()),py=(height()-1-p.y())*s[1]/std::max(1,height());auto point=[&](double depth){ren_->SetDisplayPoint(px,py,depth);ren_->DisplayToWorld();auto*q=ren_->GetWorldPoint();return std::array<double,3>{q[0]/q[3],q[1]/q[3],q[2]/q[3]};};auto a=point(0),b=point(1);if(std::abs(b[2]-a[2])<1e-9)return false;double t=-a[2]/(b[2]-a[2]);if(t<0||t>1)return false;x=-(a[0]+t*(b[0]-a[0]));y=a[1]+t*(b[1]-a[1]);return std::isfinite(x)&&std::isfinite(y)&&std::abs(x)<=1000&&std::abs(y)<=1000;}
void CityEditView::renderNow(){if(isVisible()&&isValid())win_->Render();}
void CityEditView::setMode(EditMode m,bool snap){mode_=m;snap_=snap;updateGizmo();renderNow();}
void CityEditView::overview(){auto*c=ren_->GetActiveCamera();c->SetPosition(-150,-260,235);c->SetFocalPoint(-150,0,0);c->SetViewUp(0,0,1);c->SetParallelProjection(false);ren_->ResetCameraClippingRange();renderNow();}
void CityEditView::focusSelection(){if(selected_<0)return;auto b=actors_[selected_]->GetBounds();double x=(b[0]+b[1])/2,y=(b[2]+b[3])/2,z=(b[4]+b[5])/2,s=std::max(4.,handleLength()*2.7);auto*c=ren_->GetActiveCamera();c->SetFocalPoint(x,y,z);c->SetPosition(x+s,y-s,z+s*.8);c->SetViewUp(0,0,1);ren_->ResetCameraClippingRange();renderNow();}
bool CityEditView::event(QEvent*e){if(e->type()==QEvent::DragEnter||e->type()==QEvent::DragMove){auto*d=static_cast<QDropEvent*>(e);if(d->mimeData()->hasFormat("application/x-scc-asset")){d->acceptProposedAction();return true;}}if(e->type()==QEvent::Drop){auto*d=static_cast<QDropEvent*>(e);double x,y;if(d->mimeData()->hasFormat("application/x-scc-asset")&&groundPoint(d->position(),x,y)&&dropAsset){dropAsset(d->mimeData()->data("application/x-scc-asset").toStdString(),x,y);d->acceptProposedAction();return true;}}
 if(e->type()==QEvent::MouseButtonPress){auto*m=static_cast<QMouseEvent*>(e);if(m->button()==Qt::LeftButton&&!(m->modifiers()&Qt::AltModifier)){auto pos=m->position();if(selected_>=0){auto p=pivot();auto a=project(p[0],p[1],p[2]);double best=18;int axis=-1;for(int i=0;i<3;++i)if(handles_[i]){auto q=handleEnd(i);auto b=project(q[0],q[1],q[2]);auto v=b-a;double length=std::hypot(v.x(),v.y()),d=std::hypot(pos.x()-b.x(),pos.y()-b.y());if(d<best&&(length>5||mode_==EditMode::Rotate)){axis=i;best=d;dir_=length>5?v/length:QPointF(1,0);pixelsPerUnit_=std::max(1.,length)/handleLength();}}if(axis>=0){dragAxis_=axis;dragStart_=doc_.objects[selected_];start_=pos;return true;}}int i=pick(pos);if(selectRow)selectRow(i);return true;}}
 if(e->type()==QEvent::MouseMove&&dragAxis_>=0){auto*m=static_cast<QMouseEvent*>(e);if(!(m->buttons()&Qt::LeftButton))return true;auto v=m->position()-start_;double pixels=QPointF::dotProduct(v,dir_),delta=mode_==EditMode::Move?pixels/pixelsPerUnit_:mode_==EditMode::Rotate?v.x()*.6:pixels*.012;int axis=mode_==EditMode::Scale&&(m->modifiers()&Qt::ShiftModifier)?3:dragAxis_;double snap=snap_?(mode_==EditMode::Move?.5:mode_==EditMode::Rotate?15:.1):0;auto o=editTransform(dragStart_,mode_,axis,delta,snap);if(transformRow)transformRow(selected_,o);return true;}
 if(e->type()==QEvent::MouseButtonRelease&&dragAxis_>=0){dragAxis_=-1;if(finishEdit)finishEdit();return true;}if(e->type()==QEvent::Show)QTimer::singleShot(0,this,[this]{renderNow();});return QVTKOpenGLNativeWidget::event(e);}
}
