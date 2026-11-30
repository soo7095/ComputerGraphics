#include "TestArchive.h"
#include <iostream>
#include <iomanip>
#include <locale>
#include <ctime>
#include <chrono>
using namespace scc;
static std::string text(double x){std::ostringstream o;o.imbue(std::locale::classic());o<<std::setprecision(17)<<x;return o.str();}
static std::string utc(){auto t=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());std::ostringstream o;auto* tm=std::gmtime(&t);if(tm)o<<std::put_time(tm,"%Y-%m-%dT%H:%M:%SZ");return o.str();}
int main(int argc,char**argv){try{
 if(argc!=9){std::cerr<<"Usage: scc_sweep base.cfg NEW_output_folder kp_start kp_end kp_step ki_start ki_end ki_step\n";return 1;}
 auto base=Config::load(argv[1]);base.validate();if(!graphUsesParameter(base,"pedal.graph","pedal.kp")||!graphUsesParameter(base,"pedal.graph","pedal.ki"))throw std::runtime_error("Block model does not use both pedal gains");auto p=sweepValues(std::stod(argv[3]),std::stod(argv[4]),std::stod(argv[5])),q=sweepValues(std::stod(argv[6]),std::stod(argv[7]),std::stod(argv[8]));size_t n=p.size()*q.size();if(n>200||n*std::ceil(base.d("run.duration")/base.d("run.physics_dt"))>100000000)throw std::runtime_error("Batch exceeds run or step limit");fs::path out(argv[2]);if(!fs::create_directories(out))throw std::runtime_error("Output folder already exists; choose a new folder");saveCase(out/"case.scccase",base);std::vector<fs::path> files;for(double kp:p)for(double ki:q){auto c=base;c.values["pedal.kp"]=text(kp);c.values["pedal.ki"]=text(ki);Simulation sim(c);sim.run();auto name="Sweep Kp "+text(kp)+" Ki "+text(ki);auto file=out/("run_"+std::to_string(files.size()+1)+".sccrun");ArchiveRun r{name,sim.reason(),utc(),sim.config(),sim.records()};saveRun(file,r);files.push_back(file);std::cout<<files.size()<<'/'<<n<<" "<<name<<" | "<<sim.reason()<<'\n';}exportReportFiles(out/"report.csv",files);return 0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
