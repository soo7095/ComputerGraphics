#include "ReviewData.h"
#include <algorithm>
#include <cmath>
namespace scc {
std::optional<size_t> reviewIndex(const std::vector<Sample>& d,double t){
 if(d.empty()||!std::isfinite(t)||t<d.front().t-1e-9||t>d.back().t+1e-9)return std::nullopt;
 auto it=std::lower_bound(d.begin(),d.end(),t,[](const Sample&s,double x){return s.t<x;});
 if(it==d.end())return d.size()-1;
 size_t i=size_t(it-d.begin());if(i&&t-d[i-1].t<=d[i].t-t)--i;return i;
}
std::vector<ReviewEvent> reviewEvents(const std::vector<Sample>&d,double decel){std::vector<ReviewEvent> e;for(size_t i=1;i<d.size();++i){const auto&a=d[i-1];const auto&b=d[i];if(a.scc.mode!=b.scc.mode)e.push_back({i,std::string("Mode: ")+modeName(b.scc.mode)});if(a.egoA>decel&&b.egoA<=decel)e.push_back({i,"Deceleration threshold"});if(a.rd>0&&b.rd<=0&&b.leadPresent)e.push_back({i,"Collision"});}return e;}
std::optional<double> traceValue(const Sample&s,TraceField f,bool lead){if(lead&&!s.leadPresent)return {};double x=0;switch(f){case TraceField::RunColor:return 0.;case TraceField::Speed:x=(lead?s.leadV:s.egoV)*3.6;break;case TraceField::Acceleration:x=lead?s.leadA:s.egoA;break;case TraceField::TTC:if(!s.leadPresent||s.rd<=0||s.rv>=0)return {};x=s.rd/-s.rv;break;}return std::isfinite(x)?std::optional<double>(x):std::nullopt;}
std::vector<size_t> traceIndices(const std::vector<Sample>&d,size_t maxPoints){std::vector<size_t> result;if(d.empty()||maxPoints==0)return result;if(maxPoints==1)return {0};const size_t step=std::max<size_t>(1,(d.size()-1+maxPoints-2)/(maxPoints-1));for(size_t i=0;i<d.size()-1;i+=step)result.push_back(i);result.push_back(d.size()-1);return result;}
}
