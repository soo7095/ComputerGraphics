#pragma once
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cmath>
#include <algorithm>
namespace scc {
using Table=std::vector<std::vector<double>>;
inline const std::map<std::string,double>& lateralDefaults(){static const std::map<std::string,double> d={
 {"road.path_amplitude_m",0},
 {"road.path_wavelength_m",150},
 {"scenario.lateral_mode",0},
 {"scc.pp_lookahead_min_m",6},
 {"scc.pp_lookahead_time_s",1.0},
 {"scenario.steer_angle_deg",0},
 {"scenario.lateral_y0_m",0},
 {"scenario.lateral_yaw0_deg",0},
 {"scc.lateral_ky_radpm",0.12},
 {"scc.lateral_kpsi",1.8},
 {"scc.steer_tau_s",0.15},
 {"scc.steer_max_deg",25},
 {"vehicle.yaw_inertia_kgm2",2200},
 {"tire.cornering_front_nprad",70000},
 {"tire.cornering_rear_nprad",75000},
};return d;}
inline bool isOptionalRoadFileKey(const std::string&key){return key=="road.file"||key=="road.snapshot";}
inline bool isOptionalLateralKey(const std::string&key){return lateralDefaults().count(key)>0;}

struct Config {
 std::map<std::string,std::string> values;
 static std::string trim(std::string s){auto a=s.find_first_not_of(" \t\r\n");if(a==s.npos)return {};return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);}
 static Config read(std::istream& f){Config c;std::string s,sec;while(std::getline(f,s)){s=trim(s);if(s.empty()||s[0]=='#')continue;if(s.front()=='['&&s.back()==']'){sec=s.substr(1,s.size()-2);continue;}auto p=s.find('=');if(p==s.npos||sec.empty())throw std::runtime_error("Bad config line: "+s);auto key=sec+"."+trim(s.substr(0,p));if(!c.values.emplace(key,trim(s.substr(p+1))).second)throw std::runtime_error("Duplicate key: "+key);}if(f.bad())throw std::runtime_error("Config read failed");return c;}
 static Config load(const std::string& path){std::ifstream f(path);if(!f)throw std::runtime_error("Cannot open config: "+path);return read(f);}
 void write(std::ostream& f)const{std::string sec;for(auto& kv:values){auto p=kv.first.find('.');auto s=kv.first.substr(0,p);if(s!=sec){sec=s;f<<"\n["<<sec<<"]\n";}f<<kv.first.substr(p+1)<<"="<<kv.second<<"\n";}if(!f)throw std::runtime_error("Config write failed");}
 void save(const std::string& path)const{std::ofstream f(path);if(!f)throw std::runtime_error("Cannot save config");write(f);f.close();if(!f)throw std::runtime_error("Config write failed");}
 double d(const std::string& key)const{auto it=values.find(key);if(it==values.end()){auto d=lateralDefaults().find(key);if(d!=lateralDefaults().end())return d->second;throw std::out_of_range("Missing configuration: "+key);}const auto& s=it->second;size_t i=0;double x=std::stod(s,&i);if(i!=s.size()||!std::isfinite(x))throw std::runtime_error("Invalid number: "+key);return x;}
 Table tab(const std::string& key,int cols=2)const{std::istringstream in(values.at(key));std::string row;Table t;while(std::getline(in,row,';')){std::istringstream r(row);std::vector<double> a;double v;while(r>>v){if(!std::isfinite(v))throw std::runtime_error(key);a.push_back(v);}if(!r.eof()||int(a.size())!=cols)throw std::runtime_error("Bad table: "+key);if(!t.empty()&&a[0]<=t.back()[0])throw std::runtime_error("Table x must increase: "+key);t.push_back(a);}if(t.empty())throw std::runtime_error("Empty table: "+key);return t;}
 std::vector<double> vec(const std::string& key)const{std::istringstream r(values.at(key));std::vector<double>a;double v;while(r>>v){if(!std::isfinite(v))throw std::runtime_error(key);a.push_back(v);}if(!r.eof()||a.empty())throw std::runtime_error(key);return a;}
 double mass()const{return d("vehicle.body_mass")+2*(d("vehicle.carrier_front_mass")+d("vehicle.carrier_rear_mass")+d("vehicle.wheel_front_mass")+d("vehicle.wheel_rear_mass"))+d("vehicle.extra_mass");}
 void validate()const;
};
inline double lookup(const Table&t,double x,int col=1){if(x<=t.front()[0])return t.front()[col];if(x>=t.back()[0])return t.back()[col];auto b=std::upper_bound(t.begin(),t.end(),x,[](double x,const auto&r){return x<r[0];});auto a=b-1;return (*a)[col]+(x-(*a)[0])/((*b)[0]-(*a)[0])*((*b)[col]-(*a)[col]);}
inline double clamp(double x,double a,double b){return std::clamp(x,a,b);}
inline double dead(double x,double lo,double hi){return x<lo?x-lo:(x>hi?x-hi:0.0);}
}
