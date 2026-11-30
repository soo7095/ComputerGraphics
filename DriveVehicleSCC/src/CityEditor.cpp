#include "CityEditor.h"
#include <QMenu>
#include "CityEditView.h"
#include <QTabWidget>
#include <QListWidget>
#include <QLineEdit>
#include <QCheckBox>
#include <QDrag>
#include <QMimeData>
#include <QShortcut>
#include <QKeySequence>
#include <QIcon>
#include <QPixmap>
#include <QAbstractItemView>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFile>
#include <QSaveFile>
#include <QFormLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QPainter>
#include <QMouseEvent>
#include <QWidget>
#include <QSignalBlocker>
#include <cmath>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <sstream>
namespace scc {
namespace {
// Scaled plan view with nearest-object picking and drag in world coordinates.
// Transform values are committed to the same editable table, not a second document.
class CityPlan : public QWidget {
 std::vector<CityObject> objects_;CityLayout layout_;int selected_=-1;bool dragging_=false;QPointF grab_;
 double scale()const{return std::max(.01,std::min((width()-24.)/330.,(height()-24.)/270.));}
 QPointF screen(double x,double y)const{return {width()/2.+(x-150)*scale(),height()/2.-(y-2)*scale()};}
 QPointF world(QPointF p)const{return {150+(p.x()-width()/2.)/scale(),2-(p.y()-height()/2.)/scale()};}
 static bool building(const CityObject&o){return o.asset.rfind("Building_",0)==0||o.asset.rfind("City_",0)==0;}
public:
 std::function<void(int)> selectRow;std::function<void(int,double,double)> moveRow;std::function<void()> finishEdit;
 explicit CityPlan(QWidget*p=nullptr):QWidget(p){setMinimumSize(360,330);setMouseTracking(true);setToolTip("Click object footprint to select; drag to change X/Y. Rotation, height and scale remain editable in the table.");}
 void setObjects(std::vector<CityObject> o,int row,CityLayout layout){layout_=layout;objects_=std::move(o);selected_=row;update();}
protected:
 void paintEvent(QPaintEvent*)override{QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.fillRect(rect(),QColor(34,43,48));auto drawRoad=[&](QPointF a,QPointF b){p.setPen(QPen(QColor(91,97,101),7*scale()));p.drawLine(a,b);p.setPen(QPen(QColor(216,185,72),1,Qt::DashLine));p.drawLine(a,b);};for(double y:layout_.y)drawRoad(screen(0,y),screen(300,y));for(double x:layout_.x)drawRoad(screen(x,-120),screen(x,125));for(size_t i=0;i<objects_.size();++i){auto&o=objects_[i];if(o.asset=="Plaza"&&int(i)!=selected_)continue;auto c=screen(o.x,o.y);p.save();p.translate(c);p.rotate(-o.yaw);double sx=std::max(2.,(building(o)?13.:o.asset=="Sidewalk_Straight_3m"?3.:2.)*o.sx*scale()),sy=std::max(2.,(building(o)?12.:2.)*o.sy*scale());p.setPen(QPen(int(i)==selected_?QColor(255,215,77):QColor(27,36,39),int(i)==selected_?2:1));p.setBrush(building(o)?QColor(151,176,191):o.asset=="Tree"?QColor(82,150,91):QColor(190,175,143));p.drawRect(QRectF(-sx/2,-sy/2,sx,sy));if(int(i)==selected_){p.setPen(QPen(QColor(255,215,77),2));p.drawLine(QPointF(0,0),QPointF(sx/2+5,0));}p.restore();}p.setPen(Qt::white);p.drawText(10,18,"N ↑  |  Select and drag objects");if(selected_>=0&&size_t(selected_)<objects_.size()){auto&o=objects_[selected_];p.drawText(10,height()-10,QString::fromStdString(o.asset)+QString("  (%1, %2) m").arg(o.x,0,'f',1).arg(o.y,0,'f',1));}}
 void mousePressEvent(QMouseEvent*e)override{if(e->button()!=Qt::LeftButton)return;auto pos=e->position();double best=1e9;int index=-1;for(size_t i=0;i<objects_.size();++i){auto&o=objects_[i];if(o.asset=="Plaza"&&int(i)!=selected_)continue;auto c=screen(o.x,o.y);double d=std::hypot(pos.x()-c.x(),pos.y()-c.y());double reach=std::max(8.,(building(o)?9.:2.)*std::max(o.sx,o.sy)*scale());if(d<reach&&d<best){best=d;index=int(i);}}if(index>=0){auto&o=objects_[index];grab_=world(pos)-QPointF(o.x,o.y);dragging_=true;if(selectRow)selectRow(index);}}
 void mouseMoveEvent(QMouseEvent*e)override{if(!dragging_||selected_<0||!(e->buttons()&Qt::LeftButton))return;auto q=world(e->position())-grab_;if(moveRow)moveRow(selected_,std::clamp(q.x(),-1000.,1000.),std::clamp(q.y(),-1000.,1000.));}
 void mouseReleaseEvent(QMouseEvent*)override{if(dragging_&&finishEdit)finishEdit();dragging_=false;}
};
class AssetList final:public QListWidget {public:using QListWidget::QListWidget;protected:void startDrag(Qt::DropActions)override{if(!currentItem())return;auto* mime=new QMimeData;mime->setData("application/x-scc-asset",currentItem()->data(Qt::UserRole).toString().toUtf8());auto* drag=new QDrag(this);drag->setMimeData(mime);drag->setPixmap(currentItem()->icon().pixmap(96,72));drag->exec(Qt::CopyAction);}};
}
void openCityEditor(QWidget* parent,const CityDocument& initial,const std::function<void(const CityDocument&)>& apply){
 QDialog d(parent);d.setWindowTitle("World Editor | City objects and traffic");d.resize(1500,850);auto*l=new QVBoxLayout(&d);auto*help=new QLabel("Edit object transforms in SI coordinates (+X east, +Y north, +Z up; yaw in degrees). Apply updates the 3D scene and resets the run. Grid editor regenerates roads, routes, signals and objects together. 3D: left click object, drag colored handle. Alt+left orbit, middle pan, wheel zoom. Rotate = yaw; Scale: Shift for uniform. Drag assets into 3D view. Changes are staged until Apply.");help->setWordWrap(true);l->addWidget(help);
 CityLayout currentLayout=initial.layout;CityEditHistory history(initial);bool restoring=false;auto*f=new QFormLayout;auto*count=new QSpinBox;count->setRange(0,40);auto*speed=new QDoubleSpinBox;speed->setRange(5,60);speed->setSuffix(" km/h");f->addRow("Surrounding vehicles",count);f->addRow("Traffic target speed",speed);l->addLayout(f);
 auto*t=new QTableWidget(0,8);t->setHorizontalHeaderLabels({"Asset","X [m]","Y [m]","Z [m]","Yaw [deg]","Scale X","Scale Y","Scale Z"});t->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);t->horizontalHeader()->setStretchLastSection(true);t->setSelectionBehavior(QAbstractItemView::SelectRows);t->setSelectionMode(QAbstractItemView::SingleSelection);auto*editArea=new QHBoxLayout;auto*plan=new CityPlan;auto*view=new CityEditView;auto*tabs=new QTabWidget;auto*three=new QWidget;auto*threeLayout=new QVBoxLayout(three);auto*tools=new QHBoxLayout;auto*mode=new QComboBox;mode->addItems({"Move XYZ","Rotate yaw","Scale XYZ (Shift = uniform)"});auto*snap=new QCheckBox("Snap");auto*focus=new QPushButton("Focus selection");auto*overview=new QPushButton("Overview");tools->addWidget(mode);tools->addWidget(snap);tools->addWidget(focus);tools->addWidget(overview);threeLayout->addLayout(tools);threeLayout->addWidget(view,1);tabs->addTab(three,"3D edit");tabs->addTab(plan,"Plan view");editArea->addWidget(tabs,3);auto*right=new QVBoxLayout;auto*filter=new QComboBox;filter->addItems({"All","Buildings","Road & paving","Parks & vegetation","Street furniture","Parked vehicles"});auto*search=new QLineEdit;search->setPlaceholderText("Filter asset names");auto*assets=new AssetList;assets->setViewMode(QListView::IconMode);assets->setResizeMode(QListView::Adjust);assets->setMovement(QListView::Static);assets->setIconSize(QSize(88,66));assets->setGridSize(QSize(115,100));assets->setWordWrap(true);assets->setDragEnabled(true);assets->setDragDropMode(QAbstractItemView::DragOnly);assets->setMaximumHeight(230);right->addWidget(filter);right->addWidget(search);right->addWidget(assets);right->addWidget(t,1);editArea->addLayout(right,2);l->addLayout(editArea,1);auto refreshAssets=[&]{auto previous=assets->currentItem()?assets->currentItem()->data(Qt::UserRole).toString():QString();assets->clear();for(auto& a:CityDocument::assets()){auto name=QString::fromStdString(a);if(filter->currentIndex()&&filter->currentText()!=QString::fromStdString(assetCategory(a)))continue;if(!name.contains(search->text(),Qt::CaseInsensitive))continue;auto*item=new QListWidgetItem(QIcon(cityAssetFolder()+"/thumbnails/"+name+".png"),name,assets);item->setData(Qt::UserRole,name);item->setToolTip(name);if(name==previous)assets->setCurrentItem(item);}if(!assets->currentItem()&&assets->count())assets->setCurrentRow(0);};refreshAssets();QObject::connect(filter,qOverload<int>(&QComboBox::currentIndexChanged),&d,[&](int){refreshAssets();});QObject::connect(search,&QLineEdit::textChanged,&d,[&]{refreshAssets();});QObject::connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),&d,[&](int i){view->setMode(static_cast<EditMode>(i),snap->isChecked());});QObject::connect(snap,&QCheckBox::toggled,&d,[&](bool b){view->setMode(static_cast<EditMode>(mode->currentIndex()),b);});QObject::connect(focus,&QPushButton::clicked,&d,[&]{view->focusSelection();});QObject::connect(overview,&QPushButton::clicked,&d,[&]{view->overview();});
 auto*row=new QHBoxLayout;auto button=[&](const QString&text,QHBoxLayout*layout){auto*b=new QPushButton(text);layout->addWidget(b);return b;};auto*add=button("Add",row),*del=button("Delete",row),*dup=button("Duplicate",row),*defaults=button("Generate default city",row),*grid=button("Road grid...",row),*district=button("Mixed district",row),*carla=button("CARLA city...",row),*undo=button("Undo",row),*redo=button("Redo",row);l->addLayout(row);
 auto*bottom=new QHBoxLayout;auto*load=button("Load .scccity",bottom),*save=button("Save .scccity",bottom);bottom->addStretch();auto*preview=button("Apply / Reset",bottom),*close=button("Close",bottom);l->addLayout(bottom);
 auto insert=[&](const CityObject&o){int i=t->rowCount();t->insertRow(i);auto*name=new QTableWidgetItem(QString::fromStdString(o.asset));name->setFlags(name->flags()&~Qt::ItemIsEditable);t->setItem(i,0,name);double vals[]={o.x,o.y,o.z,o.yaw,o.sx,o.sy,o.sz};for(int k=0;k<7;++k)t->setItem(i,k+1,new QTableWidgetItem(QString::number(vals[k],'g',12)));};
 auto populate=[&](const CityDocument& city){QSignalBlocker guard(t),bc(count),bs(speed);currentLayout=city.layout;t->setRowCount(0);count->setValue(city.trafficCount);speed->setValue(city.targetKmh);for(auto&o:city.objects)insert(o);};
 auto readRow=[&](int i){CityObject o;if(!t->item(i,0))throw std::runtime_error("Incomplete row");o.asset=t->item(i,0)->text().toStdString();double* vals[]={&o.x,&o.y,&o.z,&o.yaw,&o.sx,&o.sy,&o.sz};for(int k=0;k<7;++k){bool ok=false;if(!t->item(i,k+1))throw std::runtime_error("Incomplete row");*vals[k]=t->item(i,k+1)->text().toDouble(&ok);if(!ok)throw std::runtime_error("Invalid number in row "+std::to_string(i+1));}return o;};
 auto collect=[&](){CityDocument city;city.layout=currentLayout;city.trafficCount=count->value();city.targetKmh=speed->value();for(int i=0;i<t->rowCount();++i)city.objects.push_back(readRow(i));city.validate();return city;};
 auto refresh=[&]{try{auto doc=collect();plan->setObjects(doc.objects,t->currentRow(),currentLayout);view->sync(doc,t->currentRow());}catch(const std::exception&){} };
 auto warn=[&](const std::exception&e){QMessageBox::warning(&d,"City editor",QString::fromUtf8(e.what()));};
 auto buttons=[&]{undo->setEnabled(history.canUndo());redo->setEnabled(history.canRedo());};
 auto commit=[&]{if(restoring)return;try{history.commit(collect());buttons();}catch(const std::exception&e){warn(e);populate(history.current());refresh();}};
 auto select=[&](int i){if(i>=0){t->selectRow(i);t->scrollToItem(t->item(i,0));}else{t->clearSelection();t->setCurrentCell(-1,-1);}refresh();};
 plan->selectRow=select;view->selectRow=select;plan->moveRow=[&](int i,double x,double y){{QSignalBlocker guard(t);t->item(i,1)->setText(QString::number(x,'f',2));t->item(i,2)->setText(QString::number(y,'f',2));}refresh();};plan->finishEdit=commit;
 view->transformRow=[&](int i,const CityObject&o){{QSignalBlocker guard(t);double v[]={o.x,o.y,o.z,o.yaw,o.sx,o.sy,o.sz};for(int k=0;k<7;++k)t->item(i,k+1)->setText(QString::number(v[k],'g',12));}refresh();};view->finishEdit=commit;
 populate(initial);refresh();buttons();
 QObject::connect(t,&QTableWidget::cellChanged,&d,[&](int,int){commit();refresh();});QObject::connect(t,&QTableWidget::itemSelectionChanged,&d,refresh);QObject::connect(count,qOverload<int>(&QSpinBox::valueChanged),&d,[&](int){commit();});QObject::connect(speed,qOverload<double>(&QDoubleSpinBox::valueChanged),&d,[&](double){commit();});
 auto addAt=[&](const std::string&name,double x,double y){if(t->rowCount()>=1000)return;if(std::find(CityDocument::assets().begin(),CityDocument::assets().end(),name)==CityDocument::assets().end())return;CityObject o;o.asset=name;o.x=x;o.y=y;{QSignalBlocker guard(t);insert(o);}select(t->rowCount()-1);commit();};view->dropAsset=addAt;
 QObject::connect(add,&QPushButton::clicked,&d,[&]{if(assets->currentItem())addAt(assets->currentItem()->data(Qt::UserRole).toString().toStdString(),30,12);});
 QObject::connect(del,&QPushButton::clicked,&d,[&]{if(t->currentRow()>=0){QSignalBlocker guard(t);t->removeRow(t->currentRow());}commit();refresh();});
 QObject::connect(dup,&QPushButton::clicked,&d,[&]{try{if(t->currentRow()<0||t->rowCount()>=1000)return;auto o=readRow(t->currentRow());o.x=std::clamp(o.x+2,-1000.,1000.);{QSignalBlocker guard(t);insert(o);}select(t->rowCount()-1);commit();}catch(const std::exception&e){warn(e);}});
 auto restore=[&](const CityDocument& doc){restoring=true;populate(doc);restoring=false;refresh();buttons();};
 auto undoFn=[&]{if(history.canUndo())restore(history.undo());};auto redoFn=[&]{if(history.canRedo())restore(history.redo());};QObject::connect(undo,&QPushButton::clicked,&d,undoFn);QObject::connect(redo,&QPushButton::clicked,&d,redoFn);auto*undoKey=new QShortcut(QKeySequence::Undo,&d);auto*redoKey=new QShortcut(QKeySequence::Redo,&d);QObject::connect(undoKey,&QShortcut::activated,&d,undoFn);QObject::connect(redoKey,&QShortcut::activated,&d,redoFn);
 QObject::connect(defaults,&QPushButton::clicked,&d,[&]{if(QMessageBox::question(&d,"Generate city","Replace the staged objects and traffic settings?")==QMessageBox::Yes){populate(CityDocument::defaults());commit();refresh();}});
 QObject::connect(district,&QPushButton::clicked,&d,[&]{if(QMessageBox::question(&d,"Mixed district","Replace staged objects with a mixed commercial/residential, park and parking layout?")==QMessageBox::Yes){auto doc=districtCity(currentLayout);doc.trafficCount=count->value();doc.targetKmh=speed->value();populate(doc);commit();refresh();}});
 auto* carlaMenu=new QMenu(carla);
 carla->setMenu(carlaMenu);
 auto loadCarla=[&](bool expanded){
  if(QMessageBox::question(&d,"CARLA city","Replace staged objects with the selected CARLA city preset?")!=QMessageBox::Yes)return;
  auto doc=expanded?carlaExpandedCity(currentLayout):carlaDistrictCity(currentLayout);
  doc.trafficCount=count->value();doc.targetKmh=speed->value();
  populate(doc);commit();refresh();
 };
 QObject::connect(carlaMenu->addAction("100 m corridor"),&QAction::triggered,&d,[&]{loadCarla(false);});
 QObject::connect(carlaMenu->addAction("Expanded city"),&QAction::triggered,&d,[&]{loadCarla(true);});
 QObject::connect(grid,&QPushButton::clicked,&d,[&]{QDialog g(&d);g.setWindowTitle("Road grid | regenerate city");auto*form=new QFormLayout(&g);const CityLayout base;std::array<QDoubleSpinBox*,5> fields{};double values[]={currentLayout.x[0],currentLayout.x[1],currentLayout.x[2],currentLayout.y[0],currentLayout.y[2]};double bases[]={base.x[0],base.x[1],base.x[2],base.y[0],base.y[2]};const char* names[]={"West intersection X","Middle intersection X","East intersection X","South road Y","North road Y"};for(int i=0;i<5;++i){fields[i]=new QDoubleSpinBox;fields[i]->setRange(bases[i]-10,bases[i]+10);fields[i]->setDecimals(2);fields[i]->setValue(values[i]);fields[i]->setSuffix(" m");form->addRow(names[i],fields[i]);}auto*note=new QLabel("Keeps the ego road at Y=0. Replaces staged object placement, including manual edits.");note->setWordWrap(true);form->addRow(note);auto*applyGrid=new QPushButton("Regenerate");form->addRow(applyGrid);QObject::connect(applyGrid,&QPushButton::clicked,&g,[&]{try{if(QMessageBox::question(&g,"Regenerate city","Replace current staged objects?")!=QMessageBox::Yes)return;CityLayout layout;for(int i=0;i<3;++i)layout.x[i]=fields[i]->value();layout.y[0]=fields[3]->value();layout.y[2]=fields[4]->value();auto doc=CityDocument::defaults(layout);doc.trafficCount=count->value();doc.targetKmh=speed->value();populate(doc);commit();refresh();g.accept();}catch(const std::exception&e){warn(e);}});g.exec();});
 QObject::connect(save,&QPushButton::clicked,&d,[&]{try{auto city=collect();auto path=QFileDialog::getSaveFileName(&d,"Save city","Default.scccity","City (*.scccity)");if(path.isEmpty())return;if(!path.endsWith(".scccity",Qt::CaseInsensitive))path+=".scccity";std::ostringstream s;city.write(s);auto text=QByteArray::fromStdString(s.str());QSaveFile f(path);if(!f.open(QIODevice::WriteOnly)||f.write(text)!=text.size()||!f.commit())throw std::runtime_error("Cannot save city");}catch(const std::exception&e){warn(e);}});
 QObject::connect(load,&QPushButton::clicked,&d,[&]{try{auto path=QFileDialog::getOpenFileName(&d,"Load city",{},"City (*.scccity)");if(path.isEmpty())return;QFile f(path);if(!f.open(QIODevice::ReadOnly)||f.size()>1024*1024)throw std::runtime_error("Cannot open city or file too large");std::istringstream s(f.readAll().toStdString());populate(CityDocument::read(s));commit();refresh();}catch(const std::exception&e){warn(e);}});
 QObject::connect(preview,&QPushButton::clicked,&d,[&]{try{apply(collect());d.accept();}catch(const std::exception&e){warn(e);}});QObject::connect(close,&QPushButton::clicked,&d,&QDialog::reject);d.exec();
}
}
