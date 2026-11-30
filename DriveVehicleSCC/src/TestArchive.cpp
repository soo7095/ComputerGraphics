#include "TestArchive.h"
#include <iomanip>
#include <limits>
#include <locale>
#include <numeric>
namespace scc {
namespace {
constexpr size_t maxSamples=60002;
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
void put(std::ostream&o,double v){check(std::isfinite(v),"Nonfinite sample; archive not saved");o<<' '<<v;}
double get(std::istream&i,bool nonfinite=false){std::string s;check(bool(i>>s)&&s.size()<80,"Missing or invalid sample field");if(nonfinite&&(s=="inf"||s=="+inf"))return std::numeric_limits<double>::infinity();if(nonfinite&&s=="nan")return std::numeric_limits<double>::quiet_NaN();std::istringstream in(s);in.imbue(std::locale::classic());double v=0;check(bool(in>>v)&&in.eof()&&std::isfinite(v),"Invalid sample number");return v;}
int getInt(std::istream&i,int a,int b){double v=get(i);check(v>=a&&v<=b&&std::floor(v)==v,"Invalid integer field");return int(v);}
void putConfig(std::ostream&o,const Config&c){c.validate();o<<c.values.size()<<'\n';for(auto& kv:c.values)o<<std::quoted(kv.first)<<' '<<std::quoted(kv.second)<<'\n';}
Config getConfig(std::istream&i){size_t n=0;check(bool(i>>n)&&n>0&&n<=500,"Bad config size");Config c;for(size_t j=0;j<n;++j){std::string k,v;check(bool(i>>std::quoted(k)>>std::quoted(v))&&k.size()<200&&v.size()<100000&&c.values.emplace(k,v).second,"Bad config entry");}c.validate();return c;}
void putSample(std::ostream&o,const Sample&s){
 put(o, s.t);
 put(o, s.egoS);
 put(o, s.egoV);
 put(o, s.egoA);
 put(o, s.leadS);
 put(o, s.leadV);
 put(o, s.leadA);
 put(o, s.rd);
 put(o, s.rv);
 put(o, s.valid);
 put(o, s.leadPresent);
 put(o, s.scc.raw);
 put(o, s.scc.desired);
 put(o, s.scc.desiredGap);
 put(o, s.scc.cruise);
 put(o, s.scc.follow);
 put(o, s.scc.krd);
 put(o, s.scc.krv);
 if(s.scc.ttc==std::numeric_limits<double>::infinity())o<<" inf";else put(o, s.scc.ttc);
 put(o, int(s.scc.mode));
 put(o, s.scc.aeb);
 put(o, s.pedal.gas);
 put(o, s.pedal.brake);
 put(o, s.pedal.raw);
 put(o, s.pedal.saturated);
 put(o, s.pedal.filtered);
 put(o, s.pedal.integral);
 put(o, s.vehicle.s);
 put(o, s.vehicle.v);
 put(o, s.vehicle.a);
 put(o, s.vehicle.rpm);
 put(o, s.vehicle.engineTorque);
 put(o, s.vehicle.converterTorque);
 put(o, s.vehicle.brakePressure);
 put(o, s.vehicle.drag);
 put(o, s.vehicle.rolling);
 put(o, s.vehicle.gradeForce);
 put(o, s.vehicle.gear);
 put(o, s.vehicle.wheels[0].omega);
 put(o, s.vehicle.wheels[0].angle);
 put(o, s.vehicle.wheels[0].slip);
 put(o, s.vehicle.wheels[0].fx);
 put(o, s.vehicle.wheels[0].fz);
 put(o, s.vehicle.wheels[0].drive);
 put(o, s.vehicle.wheels[0].brake);
 put(o, s.vehicle.wheels[1].omega);
 put(o, s.vehicle.wheels[1].angle);
 put(o, s.vehicle.wheels[1].slip);
 put(o, s.vehicle.wheels[1].fx);
 put(o, s.vehicle.wheels[1].fz);
 put(o, s.vehicle.wheels[1].drive);
 put(o, s.vehicle.wheels[1].brake);
 put(o, s.vehicle.wheels[2].omega);
 put(o, s.vehicle.wheels[2].angle);
 put(o, s.vehicle.wheels[2].slip);
 put(o, s.vehicle.wheels[2].fx);
 put(o, s.vehicle.wheels[2].fz);
 put(o, s.vehicle.wheels[2].drive);
 put(o, s.vehicle.wheels[2].brake);
 put(o, s.vehicle.wheels[3].omega);
 put(o, s.vehicle.wheels[3].angle);
 put(o, s.vehicle.wheels[3].slip);
 put(o, s.vehicle.wheels[3].fx);
 put(o, s.vehicle.wheels[3].fz);
 put(o, s.vehicle.wheels[3].drive);
 put(o, s.vehicle.wheels[3].brake);
 const auto&l=s.lateral;
 for(double v:{l.x,l.y,l.yaw,l.vy,l.yawRate,l.ay,l.steer,l.steerCommand,l.fyFront,l.fyRear,l.slipFront,l.slipRear,l.targetY,l.targetHeading,l.trackingError,l.headingError,
  l.targetX,l.gtStation,l.gtCurvature,l.lookaheadX,l.lookaheadY,l.lookaheadDistance})put(o,v);
 o<<'\n';}
Sample getSample(std::istream&i,int version){Sample s;
 s.t=get(i,false);
 s.egoS=get(i,false);
 s.egoV=get(i,false);
 s.egoA=get(i,false);
 s.leadS=get(i,false);
 s.leadV=get(i,false);
 s.leadA=get(i,false);
 s.rd=get(i,false);
 s.rv=get(i,false);
 s.valid=getInt(i,0,1);
 s.leadPresent=getInt(i,0,1);
 s.scc.raw=get(i,false);
 s.scc.desired=get(i,false);
 s.scc.desiredGap=get(i,false);
 s.scc.cruise=get(i,false);
 s.scc.follow=get(i,false);
 s.scc.krd=get(i,false);
 s.scc.krv=get(i,false);
 s.scc.ttc=get(i,true);
 s.scc.mode=static_cast<Mode>(getInt(i,1,4));
 s.scc.aeb=getInt(i,0,1);
 s.pedal.gas=get(i,false);
 s.pedal.brake=get(i,false);
 s.pedal.raw=get(i,false);
 s.pedal.saturated=get(i,false);
 s.pedal.filtered=get(i,false);
 s.pedal.integral=get(i,false);
 s.vehicle.s=get(i,false);
 s.vehicle.v=get(i,false);
 s.vehicle.a=get(i,false);
 s.vehicle.rpm=get(i,false);
 s.vehicle.engineTorque=get(i,false);
 s.vehicle.converterTorque=get(i,false);
 s.vehicle.brakePressure=get(i,false);
 s.vehicle.drag=get(i,false);
 s.vehicle.rolling=get(i,false);
 s.vehicle.gradeForce=get(i,false);
 s.vehicle.gear=getInt(i,1,10);
 s.vehicle.wheels[0].omega=get(i,false);
 s.vehicle.wheels[0].angle=get(i,false);
 s.vehicle.wheels[0].slip=get(i,false);
 s.vehicle.wheels[0].fx=get(i,false);
 s.vehicle.wheels[0].fz=get(i,false);
 s.vehicle.wheels[0].drive=get(i,false);
 s.vehicle.wheels[0].brake=get(i,false);
 s.vehicle.wheels[1].omega=get(i,false);
 s.vehicle.wheels[1].angle=get(i,false);
 s.vehicle.wheels[1].slip=get(i,false);
 s.vehicle.wheels[1].fx=get(i,false);
 s.vehicle.wheels[1].fz=get(i,false);
 s.vehicle.wheels[1].drive=get(i,false);
 s.vehicle.wheels[1].brake=get(i,false);
 s.vehicle.wheels[2].omega=get(i,false);
 s.vehicle.wheels[2].angle=get(i,false);
 s.vehicle.wheels[2].slip=get(i,false);
 s.vehicle.wheels[2].fx=get(i,false);
 s.vehicle.wheels[2].fz=get(i,false);
 s.vehicle.wheels[2].drive=get(i,false);
 s.vehicle.wheels[2].brake=get(i,false);
 s.vehicle.wheels[3].omega=get(i,false);
 s.vehicle.wheels[3].angle=get(i,false);
 s.vehicle.wheels[3].slip=get(i,false);
 s.vehicle.wheels[3].fx=get(i,false);
 s.vehicle.wheels[3].fz=get(i,false);
 s.vehicle.wheels[3].drive=get(i,false);
 s.vehicle.wheels[3].brake=get(i,false);
 if(version>=2){auto&l=s.lateral;
  l.x=get(i);l.y=get(i);l.yaw=get(i);l.vy=get(i);l.yawRate=get(i);l.ay=get(i);
  l.steer=get(i);l.steerCommand=get(i);l.fyFront=get(i);l.fyRear=get(i);
  l.slipFront=get(i);l.slipRear=get(i);l.targetY=get(i);l.targetHeading=get(i);
  l.trackingError=get(i);l.headingError=get(i);
  if(version>=3){l.targetX=get(i);l.gtStation=get(i);l.gtCurvature=get(i);
   l.lookaheadX=get(i);l.lookaheadY=get(i);l.lookaheadDistance=get(i);}
 }else{s.lateral.x=s.egoS;}
 return s;}
void end(std::istream&i){std::string extra;check(!(i>>extra)&&i.eof(),"Unexpected trailing data");}
// Write a sibling temporary file and publish only after all data is flushed.
template<class F>void atomicNew(const fs::path&p,F f){check(!fs::exists(p),"Destination already exists");auto tmp=p;tmp+=".tmp";try{std::ofstream o(tmp,std::ios::trunc);o.imbue(std::locale::classic());o<<std::setprecision(std::numeric_limits<double>::max_digits10);check(bool(o),"Cannot open output file");f(o);o.close();check(bool(o),"Archive write failed");fs::rename(tmp,p);}catch(...){std::error_code ec;fs::remove(tmp,ec);throw;}}
std::ifstream open(const fs::path&p){std::ifstream i(p);i.imbue(std::locale::classic());check(bool(i),"Cannot open archive");return i;}
int header(std::istream&i,const char* expected,int maxVersion=1){std::string h;int v=0;check(bool(i>>h>>v)&&h==expected&&v>=1&&v<=maxVersion,"Unsupported archive format");return v;}
void putSummary(std::ostream&o,const RunSummary&m){for(double v:{m.duration,m.minGap,m.gapRmse,m.minTTC,m.axRmse,m.jerkRms,m.maxJerk,m.minAx}){if(std::isnan(v))o<<" nan";else if(v==std::numeric_limits<double>::infinity())o<<" inf";else put(o,v);}o<<' '<<m.collision<<'\n';}
RunSummary getSummary(std::istream&i){RunSummary m;m.duration=get(i);m.minGap=get(i,true);m.gapRmse=get(i,true);m.minTTC=get(i,true);m.axRmse=get(i,true);m.jerkRms=get(i,true);m.maxJerk=get(i);m.minAx=get(i);m.collision=getInt(i,0,1);return m;}
ArchiveInfo readInfo(std::istream&i){ArchiveInfo r;r.formatVersion=header(i,"SCC_RUN",3);check(bool(i>>std::quoted(r.name)>>std::quoted(r.reason)>>std::quoted(r.created)),"Missing metadata");r.config=getConfig(i);r.summary=getSummary(i);check(bool(i>>r.samples)&&r.samples>0&&r.samples<=maxSamples,"Invalid sample count");return r;}
std::string csv(const std::string&s){std::string r="\"";for(char c:s){if(c=='\"')r+='\"';r+=c;}return r+'\"';}
void cell(std::ostream&o,double v){if(std::isfinite(v))o<<v;}
}
std::string encodeCase(const Config&c){std::ostringstream out;out.imbue(std::locale::classic());out<<"SCC_CASE 1\n";putConfig(out,c);check(bool(out),"Case encoding failed");return out.str();}
void saveCase(const fs::path&p,const Config&c){atomicNew(p,[&](auto&o){o<<encodeCase(c);});}
Config loadCase(const fs::path&p){auto i=open(p);header(i,"SCC_CASE");auto c=getConfig(i);end(i);return c;}
void saveRun(const fs::path&p,const ArchiveRun&r){check(!r.data.empty()&&r.data.size()<=maxSamples,"Invalid run size");atomicNew(p,[&](auto&o){o<<"SCC_RUN 3\n"<<std::quoted(r.name)<<' '<<std::quoted(r.reason)<<' '<<std::quoted(r.created)<<'\n';putConfig(o,r.config);putSummary(o,summarize(r));o<<r.data.size()<<'\n';double prev=-1;for(auto&s:r.data){check(std::isfinite(s.t)&&s.t>=0&&s.t>prev,"Invalid sample times");prev=s.t;putSample(o,s);}});}
ArchiveInfo loadRunInfo(const fs::path&p){auto i=open(p);return readInfo(i);}
ArchiveRun loadRun(const fs::path&p){auto i=open(p);auto h=readInfo(i);ArchiveRun r{std::move(h.name),std::move(h.reason),std::move(h.created),std::move(h.config),{}};r.data.reserve(h.samples);double prev=-1;for(size_t j=0;j<h.samples;++j){auto s=getSample(i,h.formatVersion);check(s.t>=0&&s.t>prev,"Invalid sample times");prev=s.t;r.data.push_back(s);}end(i);check(r.data.back().t==h.summary.duration,"Archive duration mismatch");return r;}
RunSummary summarize(const ArchiveRun&r){RunSummary m;double nan=std::numeric_limits<double>::quiet_NaN();m.minGap=m.minTTC=std::numeric_limits<double>::infinity();m.gapRmse=m.axRmse=m.jerkRms=nan;m.collision=r.reason=="Collision";if(r.data.empty())return m;m.duration=r.data.back().t;m.minAx=r.data.front().egoA;double a2=0,g2=0,j2=0;size_t na=0,ng=0,nj=0;for(size_t k=0;k<r.data.size();++k){auto&s=r.data[k];if(s.leadPresent){m.minGap=std::min(m.minGap,s.rd);if(s.rv<0&&s.rd>0)m.minTTC=std::min(m.minTTC,s.rd/-s.rv);if(s.valid){g2+=std::pow(s.rd-s.scc.desiredGap,2);++ng;}}if(std::isfinite(s.egoA)&&std::isfinite(s.scc.desired)){a2+=std::pow(s.egoA-s.scc.desired,2);++na;m.minAx=std::min(m.minAx,s.egoA);}if(k){double j=(s.egoA-r.data[k-1].egoA)/(s.t-r.data[k-1].t);if(std::isfinite(j)){j2+=j*j;++nj;m.maxJerk=std::max(m.maxJerk,std::abs(j));}}}if(na)m.axRmse=std::sqrt(a2/na);if(ng)m.gapRmse=std::sqrt(g2/ng);if(nj)m.jerkRms=std::sqrt(j2/nj);return m;}
std::vector<double> sweepValues(double first,double last,double step){check(std::isfinite(first)&&std::isfinite(last)&&std::isfinite(step)&&step>0&&first<=last,"Invalid sweep range");check((last-first)/step<=199.0000001,"Sweep axis exceeds 200 values");std::vector<double> v;for(int n=0;n<200;++n){double x=first+n*step;if(x>last+1e-10*std::max(1.,std::abs(last)))break;v.push_back(std::min(x,last));}return v;}
namespace {
void reportHeader(std::ostream&o){o<<"name,created,reason,kp,ki,duration_s,collision,min_gap_m,gap_rmse_m,min_ttc_s,ax_rmse_mps2,jerk_rms_mps3,max_abs_jerk_mps3,min_ax_mps2\n";}
void reportRow(std::ostream&o,const ArchiveRun&r){auto m=summarize(r);o<<csv(r.name)<<','<<csv(r.created)<<','<<csv(r.reason)<<','<<r.config.d("pedal.kp")<<','<<r.config.d("pedal.ki")<<','<<m.duration<<','<<m.collision;for(double v:{m.minGap,m.gapRmse,m.minTTC,m.axRmse,m.jerkRms,m.maxJerk,m.minAx}){o<<',';cell(o,v);}o<<'\n';}
}
void exportReport(const fs::path&p,const std::vector<ArchiveRun>& runs){atomicNew(p,[&](auto&o){reportHeader(o);for(auto&r:runs)reportRow(o,r);});}
void exportReportFiles(const fs::path&p,const std::vector<fs::path>& runs){atomicNew(p,[&](auto&o){reportHeader(o);for(auto&r:runs)reportRow(o,loadRun(r));});}
}
