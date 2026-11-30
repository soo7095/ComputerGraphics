#include "WorldEditor.h"
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>
namespace scc {
void openWorldEditor(QWidget*parent,const WorldSettings&initial,
                     const std::function<void(const WorldSettings&)>&apply){
 QDialog dialog(parent);dialog.setWindowTitle("World Settings | DriveVehicleSCC v0.9");
 dialog.setMinimumWidth(490);auto*layout=new QVBoxLayout(&dialog);
 auto*info=new QLabel("Rendering world only: physical road length, grade, mu and ego dynamics remain in Simulation Setup.",&dialog);
 info->setWordWrap(true);layout->addWidget(info);
 auto*base=new QGroupBox("World composition",&dialog);auto*form=new QFormLayout(base);
 auto check=[&](const QString&label,bool v){auto*e=new QCheckBox(label,base);e->setChecked(v);form->addRow(e);return e;};
 auto*enabled=check("Enable high-fidelity road world",initial.enabled);
 auto*terrain=check("Procedural terrain and grass texture",initial.terrain);
 auto*trees=check("LOD1 pine trees (offline optimized VTK mesh)",initial.trees);
 auto*barriers=check("Roadside concrete barriers",initial.barriers);
 auto*skybox=check("HDRI panoramic skybox",initial.skybox);
 auto*ibl=check("PBR Image Based Lighting (GPU intensive)",initial.imageBasedLighting);
 auto number=[&](double lo,double hi,double val,double step,int decimals){auto*e=new QDoubleSpinBox(base);e->setRange(lo,hi);e->setValue(val);e->setSingleStep(step);e->setDecimals(decimals);return e;};
 auto*count=new QSpinBox(base);count->setRange(0,32);count->setValue(initial.treesPerSide);form->addRow("Pine trees per roadside",count);
 auto*width=number(15,150,initial.terrainWidth,5,1);form->addRow("Terrain half width [m]",width);
 auto*relief=number(0,4,initial.terrainRelief,.2,2);form->addRow("Visual terrain relief [m]",relief);
 auto*offset=number(7,45,initial.treeOffset,1,1);form->addRow("Tree lateral offset [m]",offset);
 auto*shoulder=number(.1,4,initial.roadShoulder,.25,2);form->addRow("Road shoulder width [m]",shoulder);
 auto*brightness=number(.2,2.5,initial.worldBrightness,.1,2);form->addRow("World light multiplier",brightness);
 layout->addWidget(base);
 auto*assets=new QLabel(World::bundledAssetsAvailable()?"Bundled world assets: available":"Bundled assets not found: basic colored materials will be used.",&dialog);
 layout->addWidget(assets);
 auto*hint=new QLabel("Save .sccworld to share visual settings. Open .sccworld does not replace the vehicle/road physics config.",&dialog);
 hint->setWordWrap(true);layout->addWidget(hint);
 auto read=[&]{WorldSettings s=initial;s.enabled=enabled->isChecked();s.terrain=terrain->isChecked();
  s.trees=trees->isChecked();s.barriers=barriers->isChecked();s.skybox=skybox->isChecked();s.imageBasedLighting=ibl->isChecked();
  s.treesPerSide=count->value();s.terrainWidth=width->value();s.terrainRelief=relief->value();
  s.treeOffset=offset->value();s.roadShoulder=shoulder->value();s.worldBrightness=brightness->value();return s;};
 auto populate=[&](const WorldSettings&s){enabled->setChecked(s.enabled);terrain->setChecked(s.terrain);trees->setChecked(s.trees);
  barriers->setChecked(s.barriers);skybox->setChecked(s.skybox);ibl->setChecked(s.imageBasedLighting);
  count->setValue(s.treesPerSide);width->setValue(s.terrainWidth);relief->setValue(s.terrainRelief);
  offset->setValue(s.treeOffset);shoulder->setValue(s.roadShoulder);brightness->setValue(s.worldBrightness);};
 auto*buttons=new QHBoxLayout;auto*open=new QPushButton("Open .sccworld...",&dialog);
 auto*save=new QPushButton("Save .sccworld...",&dialog);buttons->addWidget(open);buttons->addWidget(save);
 buttons->addStretch();layout->addLayout(buttons);
 QObject::connect(open,&QPushButton::clicked,&dialog,[&]{auto path=QFileDialog::getOpenFileName(&dialog,"Open world preset",{},"SCC World (*.sccworld)");
  if(path.isEmpty())return;auto value=read();QString error;if(!value.loadFile(path,&error))QMessageBox::warning(&dialog,"Open world",error);else populate(value);});
 QObject::connect(save,&QPushButton::clicked,&dialog,[&]{auto path=QFileDialog::getSaveFileName(&dialog,"Save world preset","Highway_Day.sccworld","SCC World (*.sccworld)");
  if(path.isEmpty())return;if(!path.endsWith(".sccworld",Qt::CaseInsensitive))path+=".sccworld";
  QString error;if(!read().saveFile(path,&error))QMessageBox::warning(&dialog,"Save world",error);});
 auto*box=new QDialogButtonBox(QDialogButtonBox::Apply|QDialogButtonBox::Close,&dialog);layout->addWidget(box);
 QObject::connect(box->button(QDialogButtonBox::Apply),&QPushButton::clicked,&dialog,[&]{apply(read());});
 QObject::connect(box->button(QDialogButtonBox::Close),&QPushButton::clicked,&dialog,&QDialog::accept);
 dialog.exec();
}
}
