#include "TestManager.h"
#include "ConfigParts.h"
#include "RunSort.h"
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QSaveFile>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>
#include <QSettings>
#include <QUuid>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QListWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QAbstractItemView>
#include <QCheckBox>
#include <QInputDialog>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProgressDialog>
#include <QApplication>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QRegularExpression>
#include <QSet>
#include <QThread>
#include <iomanip>
#include <locale>
#include <limits>
#include <array>
namespace scc {
namespace {
QString q(const std::string&s){return QString::fromStdString(s);}
fs::path fp(const QString&s){return fs::u8path(s.toUtf8().constData());}
QString stamp(){return QDateTime::currentDateTimeUtc().toString("yyyyMMdd_HHmmss_zzz");}
QString uuid(){return QUuid::createUuid().toString(QUuid::WithoutBraces).left(12);}
QString when(){return QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);}
QString fmt(double x){return std::isfinite(x)?QString::number(x,'f',3):QString("--");}
// Display precision is independent of numeric sort precision. Missing values rank as NaN.
class NumericRunItem final:public QTableWidgetItem {
public:explicit NumericRunItem(double v):QTableWidgetItem(fmt(v)){setData(Qt::UserRole+1,v);setTextAlignment(Qt::AlignRight|Qt::AlignVCenter);if(std::isfinite(v))setToolTip(QString::number(v,'g',17));else setToolTip("Unavailable / non-finite");}
 bool operator<(const QTableWidgetItem& other)const override{double a=data(Qt::UserRole+1).toDouble(),b=other.data(Qt::UserRole+1).toDouble();bool descending=tableWidget()&&tableWidget()->horizontalHeader()->sortIndicatorOrder()==Qt::DescendingOrder;return runMetricLess(a,b,descending);}
};
QString precise(double x){return QString::number(x,'g',17);}
QString baseline(const QString&dir){QFile f(QDir(dir).filePath("baseline.txt"));if(!f.open(QIODevice::ReadOnly))return {};return QString::fromUtf8(f.readAll()).trimmed();}
void setBaseline(const QString&dir,const QString&name){QSaveFile f(QDir(dir).filePath("baseline.txt"));auto bytes=name.toUtf8();if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit())throw std::runtime_error("Cannot write baseline marker");}
void schema(const Config&c,const Config& ref){validateConfigSchema(c,ref,ConfigScope::Full);c.validate();}
QString newCase(const QString& root,const QString&name,const Config&c){
 if(name.isEmpty()||name.size()>70||name=="."||name==".."||name.endsWith('.')||name.endsWith(' ')||name.contains(QRegularExpression("[<>:\"/\\\\|?*\\x00-\\x1f]")))throw std::runtime_error("Invalid case folder name");
 QDir d(root);if(!d.mkpath("."))throw std::runtime_error("Cannot create test project");if(d.exists(name))throw std::runtime_error("Case already exists");if(!d.mkdir(name))throw std::runtime_error("Cannot create case folder");auto path=d.filePath(name);try{saveCase(fp(QDir(path).filePath("case.scccase")),c);}catch(...){d.rmdir(name);throw;}return path;
}
QString saveSimulation(const Simulation&s,const QString&dir,const QString&name,const QString&reason){
 if(!QDir(dir).exists())throw std::runtime_error("Case folder not found");auto p=QDir(dir).filePath(stamp()+"_"+uuid()+".sccrun");ArchiveRun r{name.toStdString(),reason.toStdString(),when().toStdString(),s.config(),s.records()};saveRun(fp(p),r);return p;
}
}
TestManager::TestManager(){QSettings settings("KMU","DriveVehicleSCC");root_=settings.value("testRoot",QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath("TestProject")).toString();active_=settings.value("activeCase").toString();autoSave_=settings.value("autoArchive",true).toBool();if(QFileInfo(active_).absolutePath()!=QDir(root_).absolutePath()||!QFileInfo::exists(QDir(active_).filePath("case.scccase")))active_.clear();}
QString TestManager::ensureCase(const Config&c){if(!active_.isEmpty()&&QFileInfo::exists(QDir(active_).filePath("case.scccase")))return active_;QDir d(root_);auto def=d.filePath("Default");if(QFileInfo::exists(QDir(def).filePath("case.scccase")))active_=def;else active_=newCase(root_,"Default",c);QSettings("KMU","DriveVehicleSCC").setValue("activeCase",active_);return active_;}
void TestManager::begin(const Config&c){if(runCase_.isEmpty())runCase_=ensureCase(c);}
QString TestManager::write(const Simulation&s,const QString&dir,const QString&name,const QString&reason){return saveSimulation(s,dir,name,reason);}
QString TestManager::archiveCurrent(const Simulation&s,bool automatic){if(automatic&&(!autoSave_||!s.done()))return {};if(s.records().empty())throw std::runtime_error("No recorded run");if(lastCount_==s.records().size()&&!lastPath_.isEmpty()&&QFileInfo::exists(lastPath_))return lastPath_;begin(s.config());auto name=QString(s.config().values.count("pedal.graph")?"Block | Kp %1 / Ki %2 | %3":"Native | Kp %1 / Ki %2 | %3").arg(precise(s.config().d("pedal.kp"))).arg(precise(s.config().d("pedal.ki"))).arg(stamp());lastPath_=QFileInfo(write(s,runCase_,name,s.done()?q(s.reason()):"Partial / paused")).absoluteFilePath();lastCount_=s.records().size();return lastPath_;}
void TestManager::dialog(QWidget*parent,const Simulation&current,const std::function<Config()>& collect,const std::function<bool(const Config&)>& restore,const std::function<bool(const QString&,const QString&,Config,std::vector<Sample>)>& show){
 QDialog d(parent);d.setWindowTitle("Test Manager | persistent cases and runs");d.resize(1240,720);auto*layout=new QVBoxLayout(&d);auto*rootLabel=new QLabel;rootLabel->setWordWrap(true);layout->addWidget(rootLabel);auto*top=new QHBoxLayout;layout->addLayout(top);auto button=[&](QHBoxLayout*l,const QString&title,auto fn){auto*b=new QPushButton(title,&d);l->addWidget(b);QObject::connect(b,&QPushButton::clicked,&d,fn);return b;};auto error=[&](const std::exception&e){QMessageBox::warning(&d,"Test Manager",q(e.what()));};auto*automatic=new QCheckBox("Auto archive completed runs",&d);automatic->setChecked(autoSave_);top->addWidget(automatic);QObject::connect(automatic,&QCheckBox::toggled,&d,[&](bool v){autoSave_=v;QSettings("KMU","DriveVehicleSCC").setValue("autoArchive",v);});
 auto*split=new QHBoxLayout;layout->addLayout(split,1);auto*left=new QVBoxLayout;split->addLayout(left,1);left->addWidget(new QLabel("Test cases (multi-select for batch)"));auto*cases=new QListWidget(&d);cases->setSelectionMode(QAbstractItemView::ExtendedSelection);left->addWidget(cases,1);auto*cbar=new QHBoxLayout;left->addLayout(cbar);auto*cbar2=new QHBoxLayout;left->addLayout(cbar2);auto*cbar3=new QHBoxLayout;left->addLayout(cbar3);auto*right=new QVBoxLayout;split->addLayout(right,4);right->addWidget(new QLabel("Archived runs (click a column heading to sort ascending/descending; Ctrl/Shift to select)"));auto*runs=new QTableWidget(0,10,&d);runs->setHorizontalHeaderLabels({"Run","UTC","Kp","Ki","End","Min RD","Ax RMSE","Jerk RMS","Min TTC","Baseline"});runs->setSelectionBehavior(QAbstractItemView::SelectRows);runs->setSelectionMode(QAbstractItemView::ExtendedSelection);runs->setEditTriggers(QAbstractItemView::NoEditTriggers);runs->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);runs->horizontalHeader()->setSectionResizeMode(0,QHeaderView::Stretch);runs->horizontalHeader()->setSortIndicator(1,Qt::DescendingOrder);runs->setSortingEnabled(true);right->addWidget(runs,1);auto*rbar=new QHBoxLayout;right->addLayout(rbar);auto*rbar2=new QHBoxLayout;right->addLayout(rbar2);auto*info=new QLabel("Load case / restore parameters edits the configuration; Apply + Reset is required. Show runs only loads plots.");info->setWordWrap(true);layout->addWidget(info);
 auto selectedCase=[&](){auto*i=cases->currentItem();return i?i->data(Qt::UserRole).toString():QString();};auto selectedRuns=[&](){QStringList list;for(auto idx:runs->selectionModel()->selectedRows())list<<runs->item(idx.row(),0)->data(Qt::UserRole).toString();return list;};auto firstRun=[&](){auto x=selectedRuns();if(x.size()!=1)throw std::runtime_error("Select exactly one run");return x.front();};
 auto refreshRuns=[&](){// Disable sorting during row population; otherwise setItem may reorder incomplete rows.
  const int sortColumn=runs->horizontalHeader()->sortIndicatorSection();const auto order=runs->horizontalHeader()->sortIndicatorOrder();runs->setSortingEnabled(false);runs->setRowCount(0);auto dir=selectedCase();if(!dir.isEmpty()){auto base=baseline(dir);for(auto file:QDir(dir).entryInfoList({"*.sccrun"},QDir::Files,QDir::Name)){int row=runs->rowCount();runs->insertRow(row);auto path=file.absoluteFilePath();QStringList vals;const double missing=std::numeric_limits<double>::quiet_NaN();std::array<double,10> numeric;numeric.fill(missing);try{auto r=loadRunInfo(fp(path));schema(r.config,current.config());auto m=r.summary;numeric[2]=r.config.d("pedal.kp");numeric[3]=r.config.d("pedal.ki");numeric[5]=m.minGap;numeric[6]=m.axRmse;numeric[7]=m.jerkRms;numeric[8]=m.minTTC;vals={q(r.name),q(r.created),"","",q(r.reason),"","","","",file.fileName()==base?"YES":""};}catch(const std::exception&e){vals={file.fileName(),"", "", "", "Unreadable: "+q(e.what()),"","","","",""};}for(int k=0;k<vals.size();++k){QTableWidgetItem*i=(k==2||k==3||(k>=5&&k<=8))?static_cast<QTableWidgetItem*>(new NumericRunItem(numeric[k])):new QTableWidgetItem(vals[k]);if(k==0)i->setData(Qt::UserRole,path);runs->setItem(row,k,i);}}}if(sortColumn>=0)runs->horizontalHeader()->setSortIndicator(sortColumn,order);runs->setSortingEnabled(true);};
 auto refreshCases=[&](QString prefer=QString()){QSignalBlocker blocker(cases);cases->clear();rootLabel->setText("Project: "+QDir::toNativeSeparators(root_)+"\nActive for new runs: "+(active_.isEmpty()?QString("Default (created on Start)"):QFileInfo(active_).fileName()));if(prefer.isEmpty())prefer=active_;for(auto f:QDir(root_).entryInfoList(QDir::Dirs|QDir::NoDotAndDotDot,QDir::Name)){if(!QFileInfo::exists(QDir(f.absoluteFilePath()).filePath("case.scccase")))continue;auto*i=new QListWidgetItem(f.fileName()+(f.absoluteFilePath()==active_?" *":""),cases);i->setData(Qt::UserRole,f.absoluteFilePath());if(f.absoluteFilePath()==prefer)cases->setCurrentItem(i);}if(!cases->currentItem()&&cases->count())cases->setCurrentRow(0);refreshRuns();};
 QObject::connect(cases,&QListWidget::currentItemChanged,&d,[&]{refreshRuns();});
 button(top,"Open / choose project folder",[&]{auto p=QFileDialog::getExistingDirectory(&d,"Choose existing or new project folder",root_);if(p.isEmpty())return;root_=QDir(p).absolutePath();active_.clear();QSettings settings("KMU","DriveVehicleSCC");settings.setValue("testRoot",root_);settings.setValue("activeCase",active_);refreshCases();});
 button(top,"Archive current run",[&]{try{auto p=archiveCurrent(current,false);info->setText("Saved: "+p);refreshCases(QFileInfo(p).absolutePath());}catch(const std::exception&e){error(e);}});
 button(cbar,"Save case as...",[&]{try{auto c=collect();bool ok;auto name=QInputDialog::getText(&d,"Save case as","New case name",QLineEdit::Normal,"Following",&ok);if(ok){auto p=newCase(root_,name.trimmed(),c);active_=p;QSettings("KMU","DriveVehicleSCC").setValue("activeCase",p);refreshCases(p);}}catch(const std::exception&e){error(e);}});
 button(cbar,"Save case",[&]{try{auto dir=selectedCase();if(dir.isEmpty())throw std::runtime_error("Select an existing case; or use Save case as");auto c=collect();schema(c,current.config());auto p=QDir(dir).filePath("case.scccase");if(!QFileInfo::exists(p))throw std::runtime_error("Saved case not found");if(QMessageBox::question(&d,"Save case",QString("Replace the saved test conditions for %1 with the current GUI configuration? Existing runs and baseline are not changed.").arg(QFileInfo(dir).fileName()),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;auto bytes=QByteArray::fromStdString(encodeCase(c));QSaveFile f(p);if(!f.open(QIODevice::WriteOnly)||f.write(bytes)!=bytes.size()||!f.commit())throw std::runtime_error("Cannot save test case: "+f.errorString().toStdString());refreshCases(dir);info->setText("Case updated. Existing run snapshots are unchanged.");}catch(const std::exception&e){error(e);}});
 button(cbar2,"Duplicate",[&]{try{auto dir=selectedCase();if(dir.isEmpty())throw std::runtime_error("Select a case");auto c=loadCase(fp(QDir(dir).filePath("case.scccase")));schema(c,current.config());bool ok;auto name=QInputDialog::getText(&d,"Duplicate case","New case name",QLineEdit::Normal,QFileInfo(dir).fileName()+" copy",&ok);if(ok){auto p=newCase(root_,name.trimmed(),c);refreshCases(p);}}catch(const std::exception&e){error(e);}});
 button(cbar2,"Load case",[&]{try{auto dir=selectedCase();if(dir.isEmpty())throw std::runtime_error("Select a case");auto c=loadCase(fp(QDir(dir).filePath("case.scccase")));schema(c,current.config());if(!restore(c))return;active_=dir;QSettings("KMU","DriveVehicleSCC").setValue("activeCase",dir);d.accept();}catch(const std::exception&e){error(e);}});
 button(cbar3,"Use as group",[&]{auto dir=selectedCase();if(!dir.isEmpty()){active_=dir;QSettings("KMU","DriveVehicleSCC").setValue("activeCase",dir);refreshCases(dir);}});
 auto showOne=[&](const QString&path){auto r=loadRun(fp(path));schema(r.config,current.config());auto name=QFileInfo(QFileInfo(path).absolutePath()).fileName()+" / "+q(r.name);if(!show(path,name,std::move(r.config),std::move(r.data)))throw std::runtime_error("Comparison capacity reached; clear or delete comparisons and retry");};
 button(rbar,"Show selected in plots",[&]{try{auto x=selectedRuns();if(x.isEmpty())throw std::runtime_error("Select runs");for(auto&p:x)showOne(p);info->setText("Selected archived runs added to Run Manager.");}catch(const std::exception&e){error(e);}});
 button(rbar,"Restore parameters",[&]{try{auto p=firstRun();auto r=loadRun(fp(p));schema(r.config,current.config());if(!restore(r.config))return;active_=QFileInfo(p).absolutePath();QSettings("KMU","DriveVehicleSCC").setValue("activeCase",active_);d.accept();}catch(const std::exception&e){error(e);}});
 button(rbar,"Set baseline + show",[&]{try{auto p=firstRun();showOne(p);setBaseline(selectedCase(),QFileInfo(p).fileName());refreshRuns();info->setText("Baseline saved for this case.");}catch(const std::exception&e){error(e);}});
 button(rbar,"Show baseline",[&]{try{auto dir=selectedCase(),b=baseline(dir);if(b.isEmpty()||QFileInfo(b).fileName()!=b||!b.endsWith(".sccrun"))throw std::runtime_error("No valid baseline selected");showOne(QDir(dir).filePath(b));}catch(const std::exception&e){error(e);}});
 button(rbar2,"Export KPI report",[&]{try{auto r=selectedRuns();if(r.isEmpty())throw std::runtime_error("Select runs for report");auto p=QFileDialog::getSaveFileName(&d,"New KPI report",QDir(root_).filePath("report_"+stamp()+".csv"),"CSV (*.csv)");if(p.isEmpty())return;std::vector<fs::path> files;for(auto&f:r)files.push_back(fp(f));exportReportFiles(fp(p),files);info->setText("Report saved: "+p);}catch(const std::exception&e){error(e);}});
 button(rbar2,"View run config",[&]{try{auto r=loadRun(fp(firstRun()));QString t;for(auto&kv:r.config.values)t+=q(kv.first)+" = "+q(kv.second)+"\n";QDialog v(&d);v.setWindowTitle(q(r.name));v.resize(650,560);auto*l=new QVBoxLayout(&v);auto*e=new QPlainTextEdit(t,&v);e->setReadOnly(true);l->addWidget(e);v.exec();}catch(const std::exception&e){error(e);}});
 button(rbar2,"Delete archived run",[&]{try{auto paths=selectedRuns();if(paths.isEmpty())throw std::runtime_error("Select runs");if(QMessageBox::question(&d,"Delete archives",QString("Permanently delete %1 run file(s)? Loaded comparison copies remain in memory.").arg(paths.size()))!=QMessageBox::Yes)return;for(auto&p:paths){if(!QFile::remove(p))throw std::runtime_error("Cannot delete archive");if(baseline(selectedCase())==QFileInfo(p).fileName())QFile::remove(QDir(selectedCase()).filePath("baseline.txt"));}refreshRuns();}catch(const std::exception&e){error(e);}});
 // Simulation uses an isolated Config and no VTK; one run at a time, cancellation checked per chunk.
 struct Job{QString dir,name;Config config;};
 auto execute=[&](const std::vector<Job>&jobs){try{if(jobs.empty()||jobs.size()>200)throw std::runtime_error("Choose 1–200 runs");double ticks=0;for(auto&j:jobs){schema(j.config,current.config());ticks+=std::ceil(j.config.d("run.duration")/j.config.d("run.physics_dt"));}if(ticks>100000000)throw std::runtime_error("Batch exceeds 100 million physics steps; split into smaller batches");QProgressDialog progress("Running tests without rendering...","Cancel",0,int(jobs.size()),&d);progress.setWindowModality(Qt::ApplicationModal);progress.setMinimumDuration(0);progress.setAutoClose(false);progress.setAutoReset(false);progress.show();size_t completed=0;for(auto&j:jobs){if(progress.wasCanceled())break;progress.setLabelText(QString("%1 / %2: %3").arg(qulonglong(completed+1)).arg(qulonglong(jobs.size())).arg(j.name));Simulation s(j.config);while(!s.done()&&!progress.wasCanceled()){for(int k=0;k<500&&!s.done();++k)s.step();QApplication::processEvents();}if(progress.wasCanceled()&&!s.done())break;saveSimulation(s,j.dir,j.name,q(s.reason()));++completed;progress.setValue(int(completed));}progress.close();refreshRuns();info->setText(QString("Batch finished: %1 of %2 results archived. Active simulation unchanged.").arg(qulonglong(completed)).arg(qulonglong(jobs.size())));}catch(const std::exception&e){refreshRuns();error(e);}};
 button(rbar2,"Batch selected cases",[&]{try{std::vector<Job> jobs;for(auto*i:cases->selectedItems()){auto dir=i->data(Qt::UserRole).toString();auto c=loadCase(fp(QDir(dir).filePath("case.scccase")));jobs.push_back({dir,"Batch | "+QFileInfo(dir).fileName()+" | "+stamp(),std::move(c)});}execute(jobs);}catch(const std::exception&e){error(e);}});
 button(rbar2,"Kp / Ki sweep",[&]{try{auto dir=selectedCase();if(dir.isEmpty())throw std::runtime_error("Select a case");auto base=loadCase(fp(QDir(dir).filePath("case.scccase")));schema(base,current.config());if(!graphUsesParameter(base,"pedal.graph","pedal.kp")||!graphUsesParameter(base,"pedal.graph","pedal.ki"))throw std::runtime_error("This block model does not depend on both pedal.kp and pedal.ki. Connect Parameter blocks to command or use native PI.");QDialog sd(&d);sd.setWindowTitle("Pedal Gain sweep | base = saved case");auto*f=new QFormLayout(&sd);auto spin=[&](const QString&label,double def){auto*s=new QDoubleSpinBox(&sd);s->setDecimals(4);s->setRange(0,100);s->setValue(def);f->addRow(label,s);return s;};auto*kp0=spin("Kp start",2),*kp1=spin("Kp end",5),*kps=spin("Kp step",.5),*ki0=spin("Ki start",1),*ki1=spin("Ki end",3),*kis=spin("Ki step",.5);auto*go=new QPushButton("Run sweep (archive all completed)",&sd);f->addRow(go);QObject::connect(go,&QPushButton::clicked,&sd,&QDialog::accept);if(sd.exec()!=QDialog::Accepted)return;auto kp=sweepValues(kp0->value(),kp1->value(),kps->value()),ki=sweepValues(ki0->value(),ki1->value(),kis->value());if(kp.size()*ki.size()>200)throw std::runtime_error("Maximum 200 combinations");std::vector<Job> jobs;for(double p:kp)for(double i:ki){auto c=base;c.values["pedal.kp"]=precise(p).toStdString();c.values["pedal.ki"]=precise(i).toStdString();jobs.push_back({dir,QString("Sweep Kp %1 Ki %2").arg(precise(p)).arg(precise(i)),std::move(c)});}execute(jobs);}catch(const std::exception&e){error(e);}});
 auto*bottom=new QHBoxLayout;layout->addLayout(bottom);bottom->addStretch();button(bottom,"Close",[&]{d.accept();});refreshCases();d.exec();
}
}
