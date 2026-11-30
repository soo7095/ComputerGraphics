#include "RoadEditor.h"
#include "RoadGeometry.h"
#include <QDialog>
#include <QWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFileDialog>
#include <QMessageBox>
#include <QDir>
#include <QFileInfo>
#include <QApplication>
#include <QCoreApplication>
#include <QTimer>
#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>
namespace scc {
namespace {
constexpr double pi=3.14159265358979323846;
class RoadCanvas:public QWidget {
 RoadDocument*doc_=nullptr;double scale_=3.5,ox_=180,oy_=360;
 int kind_=0;std::vector<RoadXY> picks_;QPoint mouse_,drag_;bool moving_=false;
 std::function<void()> updated_;
 QPointF toScreen(RoadXY v)const{return {ox_+v.x*scale_,oy_-v.y*scale_};}
 RoadXY toWorld(QPointF p)const{return {(p.x()-ox_)/scale_,(oy_-p.y())/scale_};}
 void point(QPainter& p,RoadXY v,QColor c,int radius=5){p.setPen(Qt::NoPen);p.setBrush(c);p.drawEllipse(toScreen(v),radius,radius);}
public:
 RoadCanvas(RoadDocument*doc,std::function<void()> cb,QWidget*parent=nullptr):QWidget(parent),doc_(doc),updated_(std::move(cb)){
  setMinimumSize(760,560);setMouseTracking(true);setFocusPolicy(Qt::StrongFocus);}
 void setKind(int k){kind_=k;picks_.clear();update();}
 void resetPending(){picks_.clear();update();}
 void fit(){
  const auto&p=doc_->path();if(p.empty())return;double minx=p[0].x,maxx=minx,miny=p[0].y,maxy=miny;
  for(const auto&v:p){minx=std::min(minx,v.x);maxx=std::max(maxx,v.x);miny=std::min(miny,v.y);maxy=std::max(maxy,v.y);}
  minx-=doc_->width()+8;maxx+=doc_->width()+8;miny-=doc_->width()+8;maxy+=doc_->width()+8;
  scale_=std::clamp(std::min((width()-36.)/(maxx-minx),(height()-36.)/(maxy-miny)),.12,25.);
  ox_=width()/2.-(minx+maxx)/2*scale_;oy_=height()/2.+(miny+maxy)/2*scale_;update();
 }
protected:
 void paintEvent(QPaintEvent*)override{
  QPainter p(this);p.setRenderHint(QPainter::Antialiasing,true);p.fillRect(rect(),QColor(18,26,37));
  const double grid=(scale_>=4?10:(scale_>=1?25:100));
  const auto lo=toWorld(QPointF(0,height())),hi=toWorld(QPointF(width(),0));
  p.setPen(QPen(QColor(48,61,73),1));
  for(double x=std::floor(lo.x/grid)*grid;x<hi.x;x+=grid)p.drawLine(toScreen({x,lo.y}),toScreen({x,hi.y}));
  for(double y=std::floor(lo.y/grid)*grid;y<hi.y;y+=grid)p.drawLine(toScreen({lo.x,y}),toScreen({hi.x,y}));
  p.setPen(QPen(QColor(101,126,145),1));p.drawLine(toScreen({0,lo.y}),toScreen({0,hi.y}));p.drawLine(toScreen({lo.x,0}),toScreen({hi.x,0}));
  const auto&route=doc_->path();if(route.size()>1){
   QPolygonF polygon;QPainterPath center,left,right;
   const double h=doc_->width()/2;
   for(size_t i=0;i<route.size();++i){const auto&a=route[i];RoadXY l{a.x-h*std::sin(a.heading),a.y+h*std::cos(a.heading)};
    polygon<<toScreen(l);if(!i){left.moveTo(toScreen(l));center.moveTo(toScreen({a.x,a.y}));}else{left.lineTo(toScreen(l));center.lineTo(toScreen({a.x,a.y}));}}
   for(size_t i=route.size();i-->0;){const auto&a=route[i];RoadXY r{a.x+h*std::sin(a.heading),a.y-h*std::cos(a.heading)};polygon<<toScreen(r);}
   p.setPen(Qt::NoPen);p.setBrush(QColor(73,82,91));p.drawPolygon(polygon);
   p.setBrush(Qt::NoBrush);p.setPen(QPen(QColor(245,244,233),2));p.drawPath(left);
   for(size_t i=0;i<route.size();++i){const auto&a=route[i];RoadXY r{a.x+h*std::sin(a.heading),a.y-h*std::cos(a.heading)};if(!i)right.moveTo(toScreen(r));else right.lineTo(toScreen(r));}
   p.drawPath(right);p.setPen(QPen(QColor(253,194,63),1.5,Qt::DashLine));p.drawPath(center);
   p.setPen(Qt::NoPen);p.setBrush(QColor(250,193,78));for(double s=0;s<doc_->length();s+=10){auto g=doc_->sample(s);p.drawEllipse(toScreen({g.x,g.y}),2,2);}
  }
  point(p,doc_->origin(),QColor(64,224,151),6);point(p,doc_->endpoint(),QColor(255,126,71),5);
  QPolygonF preview;preview<<toScreen(doc_->endpoint());for(auto xy:picks_){preview<<toScreen(xy);point(p,xy,QColor(71,194,251),5);}
  preview<<mouse_;p.setPen(QPen(QColor(57,197,237),1,Qt::DashLine));p.setBrush(Qt::NoBrush);p.drawPolyline(preview);
  p.setPen(QColor(228,234,244));p.drawText(QRect(10,10,width()-20,38),Qt::AlignLeft|Qt::TextWordWrap,
   "Global X / Y [m] | Left click: points | Right click: cancel segment | Wheel: zoom | Middle drag: pan");
  auto loc=toWorld(mouse_);p.drawText(12,height()-13,QString("X=%1 m    Y=%2 m    grid=%3 m")
   .arg(loc.x,0,'f',1).arg(loc.y,0,'f',1).arg(grid,0,'f',0));
 }
 void mousePressEvent(QMouseEvent*e)override{
  if(e->button()==Qt::RightButton){resetPending();return;}
  if(e->button()==Qt::MiddleButton){moving_=true;drag_=e->pos();return;}
  if(e->button()!=Qt::LeftButton)return;
  RoadXY xy=toWorld(e->position());picks_.push_back(xy);
  const int needed=kind_==0?1:(kind_==1?2:3);
  if(int(picks_.size())>=needed){RoadCommand c;c.kind=kind_==0?RoadKind::Straight:(kind_==1?RoadKind::Arc:RoadKind::Bezier);c.end=picks_.back();
   if(kind_>=1)c.a=picks_[0];if(kind_==2)c.b=picks_[1];
   try{doc_->add(c);picks_.clear();updated_();}
   catch(const std::exception&exc){picks_.clear();QMessageBox::warning(this,"Invalid road segment",exc.what());}}
  update();
 }
 void mouseMoveEvent(QMouseEvent*e)override{mouse_=e->pos();if(moving_){QPoint dp=e->pos()-drag_;ox_+=dp.x();oy_+=dp.y();drag_=e->pos();}update();}
 void mouseReleaseEvent(QMouseEvent*e)override{if(e->button()==Qt::MiddleButton)moving_=false;}
 void wheelEvent(QWheelEvent*e)override{
  double factor=std::pow(1.15,e->angleDelta().y()/120.);auto pos=e->position();auto focus=toWorld(pos);scale_=std::clamp(scale_*factor,.08,80.);
  ox_=pos.x()-focus.x*scale_;oy_=pos.y()+focus.y*scale_;update();
 }
};
}
void openRoadEditor(QWidget*parent,const QString&initialPath,
                    const std::function<void(const QString&,double,double)>&apply){
 QDialog dlg(parent);dlg.setWindowTitle("Road Editor | Test Mode / Global XY / GT Waypoints");dlg.resize(1220,790);
 RoadDocument road;road.add({RoadKind::Straight,{},{},{120,0}});
 QString current=initialPath;
 if(!current.isEmpty())try{road=RoadDocument::load(current.toStdString());}catch(...){current.clear();}
 auto*main=new QVBoxLayout(&dlg);auto*tools=new QHBoxLayout;main->addLayout(tools);
 auto*type=new QComboBox;type->addItems({"Straight: 1 click", "Circular arc: midpoint + end", "Free curve: control 1 + control 2 + end"});tools->addWidget(new QLabel("Segment"));tools->addWidget(type,2);
 auto*undo=new QPushButton("Undo last segment");tools->addWidget(undo);auto*clear=new QPushButton("New road");tools->addWidget(clear);auto*fit=new QPushButton("Fit view");tools->addWidget(fit);
 auto*layout=new QHBoxLayout;main->addLayout(layout,1);
 auto*status=new QLabel;auto*canvas=new RoadCanvas(&road,[&]{status->setText(QString("%1 segments | GT length %2 m | %3 samples")
   .arg(road.commands().size()).arg(road.length(),0,'f',1).arg(road.path().size()));},&dlg);
 layout->addWidget(canvas,1);auto*side=new QWidget;side->setFixedWidth(260);auto*sideLayout=new QVBoxLayout(side);layout->addWidget(side);
 auto*form=new QFormLayout;sideLayout->addLayout(form);
 auto makeSpin=[&](double v){auto*x=new QDoubleSpinBox;x->setRange(-10000,10000);x->setDecimals(2);x->setSingleStep(1);x->setValue(v);return x;};
 auto*width=makeSpin(road.width());width->setRange(2,50);width->setSuffix(" m");auto*ox=makeSpin(road.origin().x),*oy=makeSpin(road.origin().y);
 form->addRow("Road width",width);form->addRow("Origin X",ox);form->addRow("Origin Y",oy);
 auto*instructions=new QLabel("STRAIGHT: click endpoint.\n\nARC: click a point on the circular arc, then endpoint.\n\nFREE CURVE: click two Bezier control points, then endpoint.\n\nPath is joined in authored order; yellow markers are GT waypoints at 10 m intervals.\n\nGT export samples the centerline every ~0.5 m and includes heading, curvature and road boundaries.");
 instructions->setWordWrap(true);sideLayout->addWidget(instructions);sideLayout->addStretch(1);
 auto*load=new QPushButton("Open .sccroad");auto*save=new QPushButton("Save road");auto*saveAs=new QPushButton("Save road as...");auto*csv=new QPushButton("Export GT waypoints CSV");auto*imp=new QPushButton("Import driven XY CSV");auto*use=new QPushButton("Save & use in Test Mode");
 for(auto*b:{load,save,saveAs,csv,imp,use})sideLayout->addWidget(b);
 main->addWidget(status);auto*bottom=new QHBoxLayout;bottom->addStretch(1);auto*cancel=new QPushButton("Close");bottom->addWidget(cancel);main->addLayout(bottom);
 auto refresh=[&]{status->setText(QString("%1 segments | GT length %2 m | %3 samples")
  .arg(road.commands().size()).arg(road.length(),0,'f',1).arg(road.path().size()));canvas->update();};
 auto changeDoc=[&]{width->setValue(road.width());ox->setValue(road.origin().x);oy->setValue(road.origin().y);canvas->resetPending();canvas->fit();refresh();};
 QObject::connect(type,qOverload<int>(&QComboBox::currentIndexChanged),&dlg,[&](int n){canvas->setKind(n);});
 QObject::connect(undo,&QPushButton::clicked,&dlg,[&]{road.pop();canvas->resetPending();refresh();});
 QObject::connect(clear,&QPushButton::clicked,&dlg,[&]{road.clear();current.clear();changeDoc();});
 QObject::connect(fit,&QPushButton::clicked,&dlg,[&]{canvas->fit();});
 QObject::connect(width,qOverload<double>(&QDoubleSpinBox::valueChanged),&dlg,[&](double v){road.setWidth(v);refresh();});
 QObject::connect(ox,qOverload<double>(&QDoubleSpinBox::valueChanged),&dlg,[&](double v){if(road.commands().empty()){road.setOrigin({v,road.origin().y});refresh();}});
 QObject::connect(oy,qOverload<double>(&QDoubleSpinBox::valueChanged),&dlg,[&](double v){if(road.commands().empty()){road.setOrigin({road.origin().x,v});refresh();}});
 QObject::connect(load,&QPushButton::clicked,&dlg,[&]{auto f=QFileDialog::getOpenFileName(&dlg,"Open authored test road",current,"SCC Road (*.sccroad)");if(f.isEmpty())return;
  try{road=RoadDocument::load(f.toStdString());current=f;changeDoc();}catch(const std::exception&e){QMessageBox::warning(&dlg,"Cannot open road",e.what());}});
 auto saveRoad=[&](bool ask)->bool{if(road.commands().empty()){QMessageBox::warning(&dlg,"Empty road","Add at least one segment first.");return false;}
  QString path=current;if(ask||path.isEmpty()){path=QFileDialog::getSaveFileName(&dlg,"Save test road",path.isEmpty()?QDir::homePath()+"/TestRoad.sccroad":path,"SCC Road (*.sccroad)");if(path.isEmpty())return false;}
  if(!path.endsWith(".sccroad",Qt::CaseInsensitive))path+=".sccroad";
  try{road.save(path.toStdString());current=QFileInfo(path).absoluteFilePath();return true;}
  catch(const std::exception&e){QMessageBox::warning(&dlg,"Cannot save road",e.what());return false;}};
 QObject::connect(save,&QPushButton::clicked,&dlg,[&]{saveRoad(false);});
 QObject::connect(saveAs,&QPushButton::clicked,&dlg,[&]{saveRoad(true);});
 QObject::connect(csv,&QPushButton::clicked,&dlg,[&]{QString name=current.isEmpty()?QDir::homePath()+"/Road_GT.csv":QFileInfo(current).absolutePath()+"/Road_GT.csv";
  auto path=QFileDialog::getSaveFileName(&dlg,"Export GT waypoints",name,"CSV (*.csv)");if(path.isEmpty())return;
  try{road.exportCsv(path.toStdString());}catch(const std::exception&e){QMessageBox::warning(&dlg,"Cannot export GT",e.what());}});
 QObject::connect(imp,&QPushButton::clicked,&dlg,[&]{auto file=QFileDialog::getOpenFileName(&dlg,"Import recorded vehicle XY as a new reference road",QString(),"Trajectory CSV (*.csv)");
  if(file.isEmpty())return;try{road=RoadDocument::importTrajectoryCsv(file.toStdString(),width->value());current.clear();changeDoc();
   QMessageBox::information(&dlg,"Recorded reference imported","The driven XY trace is now an editable test-road centerline. It is a recorded reference, not ground truth of the original road. Save .sccroad before using it.");}
  catch(const std::exception&e){QMessageBox::warning(&dlg,"Cannot import vehicle trace",e.what());}});
 QObject::connect(use,&QPushButton::clicked,&dlg,[&]{if(saveRoad(false)){apply(current,road.length(),road.width());dlg.accept();}});
 QObject::connect(cancel,&QPushButton::clicked,&dlg,&QDialog::reject);
 QTimer::singleShot(0,&dlg,[&]{canvas->fit();});refresh();dlg.exec();
}
}
