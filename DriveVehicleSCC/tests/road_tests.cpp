#include "RoadGeometry.h"
#include "Simulation.h"
#include "TestArchive.h"
#include <iostream>
#include <cmath>
#include <fstream>
#include <filesystem>
#include <stdexcept>
using namespace scc;
static void check(bool x,const char*t){if(!x)throw std::runtime_error(t);}
int main(int argc,char**argv){try{
 check(argc==3,"args: demo road + config");
 auto r=RoadDocument::load(argv[1]);check(r.commands().size()==4,"demo segments");
 check(r.length()>400&&r.length()<650,"road length");check(r.width()==9,"road width");
 check(r.path().size()>800,"0.5m spacing");
 auto start=r.sample(0),end=r.sample(r.length());
 check(std::abs(start.x)<1e-9&&std::abs(end.x-420)<1e-7,"global XY geometry");
 for(size_t i=1;i<r.path().size();++i){const auto&p=r.path()[i];
  check(p.s>r.path()[i-1].s,"station strictly increasing");
  check(std::isfinite(p.heading)&&std::isfinite(p.curvature),"finite heading and curvature");
  check(std::abs(p.curvature)<.25,"reasonable curvature");}
 auto point=r.sample(120);auto near=r.project(point.x-2*std::sin(point.heading),point.y+2*std::cos(point.heading));
 check(std::abs(near.crossTrack-2)<.1,"signed cross-track");check(std::abs(near.s-120)<1,"projection station");
 auto loop=r;loop.pop();check(loop.commands().size()==3,"undo");
 auto config=Config::load(argv[2]);config.values["scenario.lateral_mode"]="3";config.values["scenario.lead_enabled"]="0";
 config.values["road.file"]=argv[1];config.values["road.length"]=std::to_string(r.length());
 config.values["road.width"]="9";config.values["scenario.ego_speed_kmh"]="36";
 config.values["scc.set_speed_kmh"]="36";config.values["run.duration"]="42";
 config.values["road.snapshot"]=r.toInline();
 config.validate();Simulation sim(config);sim.run();
 double maxE=0,maxSteer=0;size_t k=0;for(const auto&s:sim.records()){
  maxE=std::max(maxE,std::abs(s.lateral.trackingError));
  maxSteer=std::max(maxSteer,std::abs(s.lateral.steerCommand));
  check(std::isfinite(s.lateral.x)&&std::isfinite(s.lateral.y)&&std::isfinite(s.lateral.gtStation),"finite GT tracking");
  check(s.lateral.gtStation>=0&&s.lateral.gtStation<=r.length()+.001,"station bounded");++k;}
 check(k>1000,"enough samples");check(maxSteer>1e-4,"controller steers");
 check(maxSteer<=.437,"steering constraint");
 // Archive portability: snapshot wins even if the original road file is missing.
 auto runArchive=std::filesystem::temp_directory_path()/"scc_road_snapshot_test.sccrun";
 auto offline=config;offline.values["road.file"]="C:/nonexistent_course_file.sccroad";
 ArchiveRun archive{"road demo","Time limit","2026-11-27T00:00:00Z",offline,sim.records()};
 saveRun(runArchive,archive);auto decoded=loadRun(runArchive);
 check(decoded.data.size()==sim.records().size(),"road archive size");
 check(decoded.data.back().lateral.gtStation==sim.records().back().lateral.gtStation,"GT station replay");
 check(decoded.data.back().lateral.lookaheadX==sim.records().back().lateral.lookaheadX,"GT lookahead replay");
 check(decoded.config.values.at("road.snapshot")==offline.values.at("road.snapshot"),"portable road reference");
 std::filesystem::remove(runArchive);

 check(maxE<.5,"road centerline Pure Pursuit tracking within demo test margin");
 // The road is authored in the global frame. Check an off-origin northbound path.
 auto temp=std::filesystem::temp_directory_path()/"road_global_xy_validation.sccroad";
 RoadDocument rotated;rotated.setOrigin({100,200});rotated.setWidth(9);
 rotated.add({RoadKind::Straight,{},{},{100,300}});rotated.save(temp.string());
 auto rotated2=RoadDocument::load(temp.string());check(std::abs(rotated2.sample(5).x-100)<1e-8&&std::abs(rotated2.sample(5).y-205)<1e-8,"rotated global XY");
 auto north=config;north.values["road.file"]=temp.string();north.values["road.snapshot"]=rotated.toInline();north.values["road.length"]="100";north.values["run.duration"]="6";
 Simulation northRun(north);northRun.run();
 check(std::abs(northRun.current().lateral.x-100)<.4,"rotated road X");
 check(northRun.current().lateral.y>240,"rotated road Y motion");
 check(std::abs(northRun.current().lateral.yaw-1.5707963267948966)<.08,"rotated heading");
 std::filesystem::remove(temp);
 // A recorded trajectory can be converted to a new road/waypoint reference.
 std::vector<RoadXY> trace{{0,0},{3,0},{6,1},{9,2},{12,3},{15,3}};
 auto traceRoad=RoadDocument::fromTrajectory(trace,7,1.);
 check(traceRoad.length()>14&&traceRoad.width()==7,"imported driven reference");

 std::cout<<"PASS ROAD: segments="<<r.commands().size()<<" length="<<r.length()<<" samples="<<r.path().size()
          <<" MaxError="<<maxE<<" MaxSteer="<<maxSteer<<" endGT="<<sim.current().lateral.gtStation<<"\n";
 return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL ROAD: "<<e.what()<<'\n';return 1;}}
