#pragma once
#include "TestArchive.h"
#include <QString>
#include <functional>
class QWidget;
namespace scc {
// Persistent project/case selection; current simulation's case is pinned at Start.
class TestManager {
 QString root_,active_,runCase_,lastPath_;size_t lastCount_=0;bool autoSave_=true;
 QString ensureCase(const Config&);QString write(const Simulation&,const QString& caseDir,const QString& name,const QString& reason);
public:
 TestManager();
 bool autoSave()const{return autoSave_;}
 QString root()const{return root_;}
 QString archiveIdFor(size_t count)const{return lastCount_==count?lastPath_:QString();}
 void begin(const Config&);void reset(){runCase_.clear();lastPath_.clear();lastCount_=0;}
 QString archiveCurrent(const Simulation&,bool automatic);
 void dialog(QWidget*,const Simulation&,const std::function<Config()>& collect,const std::function<bool(const Config&)>& restore,const std::function<bool(const QString&,const QString&,Config,std::vector<Sample>)>& show);
};
}
