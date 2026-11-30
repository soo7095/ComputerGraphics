#include "RoadGeometry.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <sstream>
namespace scc {
namespace {
constexpr double pi=3.14159265358979323846;
double dist(RoadXY a,RoadXY b){return std::hypot(a.x-b.x,a.y-b.y);}
RoadXY lerp(RoadXY a,RoadXY b,double t){return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};}
double wrap(double x){return std::remainder(x,2*pi);}
double positive(double a){a=std::fmod(a,2*pi);return a<0?a+2*pi:a;}
RoadXY bez(RoadXY p,RoadXY a,RoadXY b,RoadXY q,double t){double u=1-t;return {u*u*u*p.x+3*u*u*t*a.x+3*u*t*t*b.x+t*t*t*q.x,u*u*u*p.y+3*u*u*t*a.y+3*u*t*t*b.y+t*t*t*q.y};}
void finite(RoadXY p){if(!std::isfinite(p.x)||!std::isfinite(p.y)||std::abs(p.x)>100000||std::abs(p.y)>100000)throw std::runtime_error("Invalid / out of range road XY");}
}
void RoadDocument::rebuild(){
 finite(origin_);if(!std::isfinite(width_)||width_<2||width_>50)throw std::runtime_error("Road width must be 2..50 m");
 std::vector<RoadXY> poly{origin_};RoadXY from=origin_;
 auto emit=[&](RoadXY q){finite(q);if(dist(q,poly.back())>1e-7)poly.push_back(q);if(poly.size()>100000)throw std::runtime_error("Road has too many points");};
 for(const auto& c:commands_){
  finite(c.end);if(dist(from,c.end)<.1)throw std::runtime_error("Segment endpoint too close to previous point");
  if(c.kind==RoadKind::Straight){int n=std::max(1,int(std::ceil(dist(from,c.end)/.5)));for(int i=1;i<=n;++i)emit(lerp(from,c.end,double(i)/n));}
  else if(c.kind==RoadKind::Bezier){finite(c.a);finite(c.b);double approx=dist(from,c.a)+dist(c.a,c.b)+dist(c.b,c.end);int n=std::max(12,int(std::ceil(approx/.3)));if(n>50000)throw std::runtime_error("Bezier too long");for(int i=1;i<=n;++i)emit(bez(from,c.a,c.b,c.end,double(i)/n));}
  else if(c.kind==RoadKind::Arc){
   finite(c.a);
   const auto a=from,b=c.a,d=c.end;
   const double det=2*(a.x*(b.y-d.y)+b.x*(d.y-a.y)+d.x*(a.y-b.y));
   if(std::abs(det)<1e-7)throw std::runtime_error("Arc points collinear; move the midpoint");
   const double aa=a.x*a.x+a.y*a.y,bb=b.x*b.x+b.y*b.y,dd=d.x*d.x+d.y*d.y;
   RoadXY center{(aa*(b.y-d.y)+bb*(d.y-a.y)+dd*(a.y-b.y))/det,
      (aa*(d.x-b.x)+bb*(a.x-d.x)+dd*(b.x-a.x))/det};
   double radius=dist(a,center);if(radius<.1||radius>100000)throw std::runtime_error("Bad arc radius");
   double t0=std::atan2(a.y-center.y,a.x-center.x),tm=std::atan2(b.y-center.y,b.x-center.x),t1=std::atan2(d.y-center.y,d.x-center.x);
   double sense=det>0?1:-1;
   double sweep=positive(sense*(t1-t0)),mid=positive(sense*(tm-t0));if(mid>sweep+1e-8)sweep+=2*pi;
   if(sweep>2*pi+1e-8||sweep<1e-5)throw std::runtime_error("Ambiguous arc sweep");
   int n=std::max(8,int(std::ceil(radius*sweep/.4)));if(n>50000)throw std::runtime_error("Arc too long");
   for(int i=1;i<=n;++i){double theta=t0+sense*sweep*double(i)/n;emit({center.x+radius*std::cos(theta),center.y+radius*std::sin(theta)});}
   // Snap numerical roundoff at last waypoint to the authored endpoint.
   poly.back()=d;
  }else throw std::runtime_error("Unknown road segment");
  from=c.end;
 }
 std::vector<double> lengths(poly.size(),0);for(size_t i=1;i<poly.size();++i)lengths[i]=lengths[i-1]+dist(poly[i-1],poly[i]);
 if(lengths.back()>5000)throw std::runtime_error("Road maximum 5000 m");
 path_.clear();double total=lengths.back();if(total<1e-6){path_.push_back({0,origin_.x,origin_.y,0,0});return;}
 int n=std::max(1,int(std::ceil(total/.5)));path_.reserve(n+1);
 size_t j=1;for(int i=0;i<=n;++i){double s=total*i/n;while(j+1<lengths.size()&&lengths[j]<s)++j;
  double a=lengths[j-1],b=lengths[j],u=b>a?(s-a)/(b-a):0;
  auto p=lerp(poly[j-1],poly[j],u);path_.push_back({s,p.x,p.y,0,0});}
 // Finite difference headings + curvature give continuous-valued GT for all segment types.
 for(int i=0;i<=n;++i){int ia=std::max(0,i-1),ib=std::min(n,i+1);
  path_[i].heading=std::atan2(path_[ib].y-path_[ia].y,path_[ib].x-path_[ia].x);}
 for(int i=0;i<=n;++i){int ia=std::max(0,i-1),ib=std::min(n,i+1);
  double ds=path_[ib].s-path_[ia].s;
  path_[i].curvature=ds>0?wrap(path_[ib].heading-path_[ia].heading)/ds:0;}
}
RoadGT RoadDocument::sample(double s)const{
 if(path_.empty())throw std::runtime_error("No road GT");
 if(s<=0)return path_.front();if(s>=length())return path_.back();
 auto it=std::lower_bound(path_.begin(),path_.end(),s,[](const RoadGT&p,double v){return p.s<v;});
 const auto& b=*it;const auto&a=*(it-1);double t=(s-a.s)/(b.s-a.s);
 return {s,a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),wrap(a.heading+t*wrap(b.heading-a.heading)),a.curvature+t*(b.curvature-a.curvature)};
}
RoadProjection RoadDocument::project(double x,double y)const{
 if(path_.size()<2)throw std::runtime_error("Road has no traversable segments");
 double best=std::numeric_limits<double>::infinity();RoadProjection out{};
 for(size_t i=1;i<path_.size();++i){const auto&a=path_[i-1],&b=path_[i];double dx=b.x-a.x,dy=b.y-a.y,den=dx*dx+dy*dy;if(den<1e-12)continue;
  double t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/den,0.,1.);
  double px=a.x+dx*t,py=a.y+dy*t,d2=(x-px)*(x-px)+(y-py)*(y-py);
  if(d2<best){best=d2;out.s=a.s+t*(b.s-a.s);out.x=px;out.y=py;
   out.heading=std::atan2(dy,dx);out.curvature=a.curvature+t*(b.curvature-a.curvature);
   out.crossTrack=-(x-px)*std::sin(out.heading)+(y-py)*std::cos(out.heading);out.distance=std::sqrt(d2);}}
 return out;
}

RoadDocument RoadDocument::fromTrajectory(const std::vector<RoadXY>& xy,double width,double spacing){
 if(xy.size()<2||spacing<.25||spacing>50)throw std::runtime_error("Trajectory needs >=2 XY points and spacing .25..50m");
 RoadDocument out;out.width_=width;out.origin_=xy.front();finite(out.origin_);RoadXY last=xy.front();
 for(size_t i=1;i<xy.size();++i){finite(xy[i]);if(dist(xy[i],last)>=spacing){RoadCommand c;c.kind=RoadKind::Straight;c.end=xy[i];out.commands_.push_back(c);last=xy[i];}}
 if(dist(last,xy.back())>.1){RoadCommand c;c.kind=RoadKind::Straight;c.end=xy.back();out.commands_.push_back(c);}
 if(out.commands_.empty())throw std::runtime_error("Recorded driving distance too short");
 out.rebuild();return out;
}
RoadDocument RoadDocument::importTrajectoryCsv(const std::string& file,double width){
 std::ifstream in(file);if(!in)throw std::runtime_error("Cannot open trajectory CSV");
 std::string header;if(!std::getline(in,header))throw std::runtime_error("Empty trajectory CSV");
 auto split=[](const std::string&line){std::vector<std::string>v;std::stringstream ss(line);std::string x;while(std::getline(ss,x,','))v.push_back(x);return v;};
 const auto names=split(header);int xi=-1,yi=-1;
 for(size_t i=0;i<names.size();++i){auto name=names[i];name.erase(std::remove_if(name.begin(),name.end(),[](unsigned char c){return c==' '||c=='\r'||c=='\n';}),name.end());
  if(name=="global_x_m"||name=="x_m"||name=="x")xi=int(i);
  if(name=="global_y_m"||name=="y_m"||name=="y")yi=int(i);}
 if(xi<0||yi<0)throw std::runtime_error("CSV columns global_x_m,global_y_m required");
 std::vector<RoadXY> xy;std::string line;while(std::getline(in,line)){auto fields=split(line);
  if(int(fields.size())<=std::max(xi,yi))continue;
  try{RoadXY p{std::stod(fields[size_t(xi)]),std::stod(fields[size_t(yi)])};finite(p);xy.push_back(p);}catch(const std::exception&){throw std::runtime_error("Invalid CSV waypoint numeric value");}
  if(xy.size()>100000)throw std::runtime_error("Too many input waypoints");}
 return fromTrajectory(xy,width);
}

RoadDocument RoadDocument::load(const std::string& file){
 std::ifstream f(file);if(!f)throw std::runtime_error("Cannot open road file: "+file);return read(f);
}
RoadDocument RoadDocument::fromInline(const std::string& snapshot){
 if(snapshot.size()>100000)throw std::runtime_error("Road snapshot too large");
 std::string text=snapshot;std::replace(text.begin(),text.end(),'|','\n');
 std::istringstream f(text);return read(f);
}
std::string RoadDocument::toInline()const{
 std::ostringstream out;out<<std::setprecision(15)<<"SCCROAD_V1|WIDTH "<<width_<<"|ORIGIN "<<origin_.x<<' '<<origin_.y;
 for(const auto&c:commands_){if(c.kind==RoadKind::Straight)out<<"|STRAIGHT "<<c.end.x<<' '<<c.end.y;
  else if(c.kind==RoadKind::Arc)out<<"|ARC "<<c.a.x<<' '<<c.a.y<<' '<<c.end.x<<' '<<c.end.y;
  else out<<"|BEZIER "<<c.a.x<<' '<<c.a.y<<' '<<c.b.x<<' '<<c.b.y<<' '<<c.end.x<<' '<<c.end.y;}
 return out.str();
}
RoadDocument RoadDocument::read(std::istream&f){
 std::string line,tag;bool header=false,haveOrigin=false,haveWidth=false;RoadDocument road;
 while(std::getline(f,line)){
  if(auto k=line.find('#');k!=std::string::npos)line.resize(k);
  std::istringstream in(line);if(!(in>>tag))continue;
  if(tag=="SCCROAD_V1"){if(header)throw std::runtime_error("Duplicate road header");header=true;continue;}
  if(!header)throw std::runtime_error("Road file missing SCCROAD_V1 header");
  if(tag=="WIDTH"){double w; if(!(in>>w))throw std::runtime_error("Bad road width");road.setWidth(w);haveWidth=true;}
  else if(tag=="ORIGIN"){RoadXY p;if(!(in>>p.x>>p.y))throw std::runtime_error("Bad road origin");if(!road.commands_.empty())throw std::runtime_error("ORIGIN must precede segments");road.setOrigin(p);haveOrigin=true;}
  else if(tag=="STRAIGHT"){RoadCommand c;c.kind=RoadKind::Straight;if(!(in>>c.end.x>>c.end.y))throw std::runtime_error("Bad STRAIGHT");road.add(c);}
  else if(tag=="ARC"){RoadCommand c;c.kind=RoadKind::Arc;if(!(in>>c.a.x>>c.a.y>>c.end.x>>c.end.y))throw std::runtime_error("Bad ARC");road.add(c);}
  else if(tag=="BEZIER"){RoadCommand c;c.kind=RoadKind::Bezier;if(!(in>>c.a.x>>c.a.y>>c.b.x>>c.b.y>>c.end.x>>c.end.y))throw std::runtime_error("Bad BEZIER");road.add(c);}
  else throw std::runtime_error("Unknown road command: "+tag);
  std::string trailing;if(in>>trailing)throw std::runtime_error("Extra values in road command: "+tag);
 }
 if(!header||!haveOrigin||!haveWidth||road.commands_.empty())throw std::runtime_error("Incomplete road file");return road;
}
void RoadDocument::save(const std::string& file)const{
 std::ofstream out(file);if(!out)throw std::runtime_error("Cannot write road file");out<<std::setprecision(14)<<"SCCROAD_V1\nWIDTH "<<width_<<"\nORIGIN "<<origin_.x<<' '<<origin_.y<<'\n';
 for(const auto&c:commands_){
  if(c.kind==RoadKind::Straight)out<<"STRAIGHT "<<c.end.x<<' '<<c.end.y;
  else if(c.kind==RoadKind::Arc)out<<"ARC "<<c.a.x<<' '<<c.a.y<<' '<<c.end.x<<' '<<c.end.y;
  else out<<"BEZIER "<<c.a.x<<' '<<c.a.y<<' '<<c.b.x<<' '<<c.b.y<<' '<<c.end.x<<' '<<c.end.y;
  out<<'\n';}
 if(!out)throw std::runtime_error("Road save failed");
}
void RoadDocument::exportCsv(const std::string& file)const{
 std::ofstream out(file);if(!out)throw std::runtime_error("Cannot write GT waypoints");out<<"s_m,global_x_m,global_y_m,heading_rad,curvature_1pm,left_boundary_x_m,left_boundary_y_m,right_boundary_x_m,right_boundary_y_m\n"<<std::setprecision(12);
 for(const auto&p:path_){double nx=-std::sin(p.heading),ny=std::cos(p.heading),h=width_/2;
  out<<p.s<<','<<p.x<<','<<p.y<<','<<p.heading<<','<<p.curvature<<','<<p.x+h*nx<<','<<p.y+h*ny<<','<<p.x-h*nx<<','<<p.y-h*ny<<'\n';}
 if(!out)throw std::runtime_error("GT export failed");
}
}
