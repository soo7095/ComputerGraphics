#include "City.h"
#include <iomanip>
#include <limits>
namespace scc {
namespace { constexpr double pi=3.141592653589793; constexpr double half=1.75, radius=6.5;
 double dist(CityPose a,CityPose b){return std::hypot(a.x-b.x,a.y-b.y);}
 CityPose add(CityPose a,CityPose b,double k){return {a.x+k*b.x,a.y+k*b.y,0};}
 CityPose dir(CityPose a,CityPose b){double d=dist(a,b);return {(b.x-a.x)/d,(b.y-a.y)/d,0};}
 CityPose offset(CityPose p,CityPose d){return {p.x+half*d.y,p.y-half*d.x,0};}
 void append(CityRoute&r,CityPose p){if(r.points.empty()){r.points.push_back(p);r.stations.push_back(0);}else if(dist(r.points.back(),p)>1e-8){r.stations.push_back(r.stations.back()+dist(r.points.back(),p));r.points.push_back(p);}}
 int junction(CityPose p,const CityLayout& layout){auto js=CityTraffic::junctions(layout);for(int i=0;i<int(js.size());++i)if(std::hypot(js[i].x-p.x,js[i].y-p.y)<.01)return i;return -1;}
 CityRoute route(std::vector<CityPose> nodes,bool loop,const CityLayout& layout){CityRoute r;r.loop=loop;const int n=int(nodes.size());
  if(!loop)append(r,offset(nodes.front(),dir(nodes[0],nodes[1])));
  for(int i=loop?0:1;i<(loop?n:n-1);++i){auto p=nodes[i],d=dir(nodes[(i+n-1)%n],p),e=dir(p,nodes[(i+1)%n]);auto a=add(offset(p,d),d,-radius),b=add(offset(p,e),e,radius);append(r,a);int j=junction(p,layout);if(j>=0)r.gates.push_back({r.length(),j,std::abs(d.x)>.5});
   if(std::abs(d.x-e.x)+std::abs(d.y-e.y)<.01)append(r,b);else {auto ctrl=add(a,d,radius-half);for(int k=1;k<=12;++k){double u=k/12.,v=1-u;append(r,{v*v*a.x+2*v*u*ctrl.x+u*u*b.x,v*v*a.y+2*v*u*ctrl.y+u*u*b.y,0});}}
  }
  if(loop)append(r,r.points.front());else append(r,offset(nodes.back(),dir(nodes[n-2],nodes[n-1])));return r;
 }
 double phase(int j,double t){return std::fmod(t+4.0*(j%3)+2.0*(j/3),44.0);}
}
const std::vector<std::string>& CityDocument::assets(){static const std::vector<std::string> a={"Building_Large_2","Building_Medium_2_001","Building_Small_1","Sidewalk_Straight_3m","Sidewalk_Corner_Round_3m","Prop_Planter_Single","Prop_Bollard","Prop_ManholeCover","Prop_Drain","Prop_ACUnit","Tree","Lamp","Bench","Plaza","City_Office","City_Apartments","City_Shops","City_Civic","Park_Fountain","Park_Playground","Parking_Lot","Parked_Sedan","Parked_Van","Parked_Bus","Parked_Truck","Building_CarlaHotel","Building_CarlaBlock","Prop_CarlaBench","Prop_CarlaSign","Prop_CarlaLamp","Prop_CarlaSignalHead","Tree_CarlaPalm","Parked_CarlaFuso"};return a;}
void CityLayout::validate()const{const CityLayout base;for(size_t i=0;i<3;++i){if(!std::isfinite(x[i])||!std::isfinite(y[i])||std::abs(x[i]-base.x[i])>10||std::abs(y[i]-base.y[i])>10)throw std::runtime_error("Grid positions must remain within 10 m of default");}if(std::abs(y[1]-base.y[1])>1e-9)throw std::runtime_error("Ego road center must remain at y=1.75 m");}
CityDocument CityDocument::defaults(CityLayout layout){layout.validate();CityDocument d;d.layout=layout;auto add=[&](std::string a,double x,double y,double z=0,double yaw=0,double sx=1,double sy=1,double sz=1){d.objects.push_back({std::move(a),x,y,z,yaw,sx,sy,sz});};
 // Build compact blocks along the street grid. Footprints below conservatively
 // bound all seven bundled meshes (including roof overhangs).
 const double xe[]={0,layout.x[0],layout.x[1],layout.x[2],300};
 const double ye[]={-120,layout.y[0],layout.y[1],layout.y[2],125};
 const std::string types[]={"Building_Large_2","Building_Medium_2_001","Building_Small_1","City_Office","City_Apartments","City_Shops","City_Civic"};
 const double hx[]={10.32,7.53,6.23,8.23,7.72,9.23,9.23},hy[]={8.32,6.53,7.27,7.23,6.23,5.73,7.73};
 for(int i=0;i<4;++i)for(int j=0;j<4;++j){
  const double left=xe[i]+10.5,right=xe[i+1]-10.5,bottom=ye[j]+10.5,top=ye[j+1]-10.5;
  const double w=right-left,h=top-bottom;
  for(int u=0;u<3;++u)for(int v=0;v<2;++v)add("Plaza",left+w*(u+.5)/3,bottom+h*(.25+.5*v),.03,0,w/6,h/4,1);
  // Keep a walkway between building footprints and the road, even on shifted grids.
  for(int u=0;u<2;++u)for(int v=0;v<2;++v){int k=(i*3+j*2+u+v*3)%7;int turn=(i+j+u+v)%4;
   const double sx=std::min(1.,(w/4-1.2)/(turn%2?hy[k]:hx[k]));
   const double sy=std::min(1.,(h/4-1.2)/(turn%2?hx[k]:hy[k]));
   const double scale=std::max(.2,std::min(sx,sy));
   add(types[k],left+w*(.25+.5*u),bottom+h*(.25+.5*v),.08,90*turn,scale,scale,.70+.12*((i+j+u+v)%4));
  }
 }
 for(double cy:layout.y)for(int side:{-1,1})for(double x=9;x<300;x+=12){bool clear=true;for(double j:layout.x)if(std::abs(x-j)<14)clear=false;if(!clear)continue;add("Sidewalk_Straight_3m",x,cy+side*5.0,0,side==1?180:0,4,1,1);if(int(x)%24==9)add("Lamp",x,cy+side*5.0,.15,side==1?180:0);}
 for(double cx:layout.x)for(int side:{-1,1})for(double y=-110;y<120;y+=12){bool clear=true;for(double j:layout.y)if(std::abs(y-j)<14)clear=false;if(clear){add("Sidewalk_Straight_3m",cx+side*5,y,0,side==1?90:-90,4,1,1);if(int(y+110)%24==0)add("Lamp",cx+side*5,y,.15,90);}}
 // Street trees at block ends, beyond the curb and clear of junctions.
 const double edges[]={0,layout.x[0],layout.x[1],layout.x[2],300};
 for(double cy:layout.y)for(int side:{-1,1})for(int i=0;i<4;++i)for(double x:{edges[i]+13,edges[i+1]-13})add("Tree",x,cy+side*9.2,0,(i*67+side*17)%360,1.25,1.25,1.35);
 for(auto j:CityTraffic::junctions(layout)){for(int a:{-1,1})for(int b:{-1,1}){add("Sidewalk_Corner_Round_3m",j.x+a*5,j.y+b*5,0,(a==1?(b==1?0:90):(b==1?270:180)));add("Prop_Bollard",j.x+a*8,j.y+b*5,.15);}
 add("Prop_ManholeCover",j.x+2,j.y+1,.025);}
 return d;
}
void CityDocument::validate()const{layout.validate();if(trafficCount<0||trafficCount>40||!std::isfinite(targetKmh)||targetKmh<5||targetKmh>60||objects.size()>1000)throw std::runtime_error("Invalid city traffic settings or object count (max 1000)");for(auto&o:objects){if(std::find(assets().begin(),assets().end(),o.asset)==assets().end())throw std::runtime_error("Unknown city asset: "+o.asset);for(double a:{o.x,o.y,o.z,o.yaw,o.sx,o.sy,o.sz})if(!std::isfinite(a))throw std::runtime_error("Nonfinite object transform");if(std::abs(o.x)>1000||std::abs(o.y)>1000||std::abs(o.z)>100||std::abs(o.yaw)>36000||std::min({o.sx,o.sy,o.sz})<.05||std::max({o.sx,o.sy,o.sz})>20)throw std::runtime_error("Object transform out of range");}}
void CityDocument::write(std::ostream&f)const{validate();f<<"SCC_CITY 2\n"<<trafficCount<<' '<<std::setprecision(17)<<targetKmh<<' '<<objects.size()<<'\n'<<layout.x[0]<<' '<<layout.x[1]<<' '<<layout.x[2]<<' '<<layout.y[0]<<' '<<layout.y[2]<<'\n';for(auto&o:objects)f<<o.asset<<' '<<o.x<<' '<<o.y<<' '<<o.z<<' '<<o.yaw<<' '<<o.sx<<' '<<o.sy<<' '<<o.sz<<'\n';if(!f)throw std::runtime_error("City write failed");}
CityDocument CityDocument::read(std::istream&f){CityDocument d;std::string magic;int ver;size_t n;if(!(f>>magic>>ver)||magic!="SCC_CITY"||(ver!=1&&ver!=2)||!(f>>d.trafficCount>>d.targetKmh>>n)||n>1000)throw std::runtime_error("Invalid .scccity header");if(ver==2&&!(f>>d.layout.x[0]>>d.layout.x[1]>>d.layout.x[2]>>d.layout.y[0]>>d.layout.y[2]))throw std::runtime_error("Invalid grid layout");for(size_t i=0;i<n;++i){CityObject o;if(!(f>>o.asset>>o.x>>o.y>>o.z>>o.yaw>>o.sx>>o.sy>>o.sz))throw std::runtime_error("Invalid .scccity object");d.objects.push_back(o);}std::string extra;if(f>>extra)throw std::runtime_error("Unexpected city data");d.validate();return d;}
Config cityConfig(Config c){c.values["road.length"]="300";c.values["road.width"]="3.5";c.values["road.grade_percent"]="0";c.values["road.path_amplitude_m"]="0";c.values["road.snapshot"]="";c.values["road.file"]="";c.values["scenario.lateral_mode"]="0";c.values["scenario.lead_enabled"]="0";if(c.d("vehicle.length")>=40)throw std::runtime_error("Vehicle too long for city start");c.values["scenario.ego_front"]=std::to_string(clamp(c.d("scenario.ego_front"),c.d("vehicle.length"),40.));c.validate();return c;}
std::array<CityJunction,9> CityTraffic::junctions(const CityLayout& layout){std::array<CityJunction,9> j{};size_t i=0;for(double y:layout.y)for(double x:layout.x)j[i++]={x,y};return j;}
bool CityTraffic::green(int j,bool h,double t){double p=phase(j,t);return h?p<18:p>=22&&p<40;}
bool CityTraffic::yellow(int j,bool h,double t){double p=phase(j,t);return h?p>=18&&p<21:p>=40&&p<43;}
std::vector<CityRoute> CityTraffic::network(const CityLayout& layout){layout.validate();auto&x=layout.x;auto&y=layout.y;std::vector<CityRoute> r;for(double cy:y){r.push_back(route({{0,cy},{x[0],cy},{x[1],cy},{x[2],cy},{300,cy}},false,layout));r.push_back(route({{300,cy},{x[2],cy},{x[1],cy},{x[0],cy},{0,cy}},false,layout));}for(double cx:x){r.push_back(route({{cx,-120},{cx,y[0]},{cx,y[1]},{cx,y[2]},{cx,125}},false,layout));r.push_back(route({{cx,125},{cx,y[2]},{cx,y[1]},{cx,y[0]},{cx,-120}},false,layout));}for(int i=0;i<2;++i)for(int j=0;j<2;++j)r.push_back(route({{x[i],y[j]},{x[i],y[j+1]},{x[i+1],y[j+1]},{x[i+1],y[j]}},true,layout));return r;}
CityPose CityRoute::sample(double s)const{if(loop){s=std::fmod(s,length());if(s<0)s+=length();}else s=clamp(s,0,length());auto it=std::upper_bound(stations.begin(),stations.end(),s);size_t b=std::max(size_t(1),std::min(size_t(it-stations.begin()),stations.size()-1)),a=b-1;double u=(s-stations[a])/(stations[b]-stations[a]);auto p=points[a],q=points[b];return {p.x+(q.x-p.x)*u,p.y+(q.y-p.y)*u,std::atan2(q.y-p.y,q.x-p.x)};}
double CityTraffic::distanceAhead(const CityRoute&r,double from,double to){double d=to-from;if(r.loop&&d<0)d+=r.length();return d;}
double CityTraffic::idm(double v,double target,double gap,double leader){double s=2+std::max(0.,v*1.4+v*(v-leader)/(2*std::sqrt(1.6*2.2)));double free=1-std::pow(v/std::max(.1,target),4);return clamp(1.6*(free-std::pow(s/std::max(.1,gap),2)),-6.,1.6);}
CityTraffic::CityTraffic(const CityDocument&d,double egoFront,double egoLength):doc_(d),routes_(network(d.layout)),egoLength_(egoLength){d.validate();for(int i=0;i<d.trafficCount;++i){int preferred=(i==0?2:(i*7+2)%int(routes_.size()));int chosen=-1;double s=0;for(int offset=0;offset<int(routes_.size())&&chosen<0;++offset){int r=(preferred+offset)%int(routes_.size());auto&path=routes_[r];for(int attempt=0;attempt<60;++attempt){s=(i==0&&offset==0&&attempt==0?std::min(egoFront+25.,52.):12+std::fmod(i*29.+attempt*13.,path.length()-24));auto p=path.sample(s);bool ok=std::hypot(p.x-egoFront,p.y)>12;for(auto j:junctions(doc_.layout))if(std::hypot(p.x-j.x,p.y-j.y)<10)ok=false;for(auto&c:cars_)if(dist(p,routes_[c.route].sample(c.s))<12)ok=false;if(ok){chosen=r;break;}}}if(chosen>=0)cars_.push_back({i,chosen,s,d.targetKmh/3.6*.45,0});else throw std::runtime_error("Unable to place city traffic");}}
// Project another front bumper onto this car's directed polyline; rejects opposing/cross traffic.
double CityTraffic::gapTo(const Car&c,const CityPose&p,double length,double*projected)const{const auto&r=routes_[c.route];double best=1e6;for(size_t i=1;i<r.points.size();++i){auto a=r.points[i-1],b=r.points[i];double dx=b.x-a.x,dy=b.y-a.y,l=std::hypot(dx,dy);if((dx*std::cos(p.yaw)+dy*std::sin(p.yaw))/l<.65)continue;double u=((p.x-a.x)*dx+(p.y-a.y)*dy)/(l*l);if(u<0||u>1)continue;if(std::hypot(p.x-a.x-u*dx,p.y-a.y-u*dy)>1.2)continue;double s=r.stations[i-1]+u*l,d=distanceAhead(r,c.s,s);if(d>0&&d<best)best=d;}if(projected)*projected=best;return best-length;}
bool CityTraffic::blocked(const CityRoute::Gate&g,int id,double egoFront)const{auto j=junctions(doc_.layout)[g.junction];if(!g.horizontal&&std::abs(j.y-roadCenter)<.1&&egoFront>j.x-radius+.1&&egoFront-egoLength_<=j.x+radius)return true;for(auto&other:cars_){if(other.id==id)continue;auto p=routes_[other.route].sample(other.s);if(std::abs(p.x-j.x)<radius+carLength&&std::abs(p.y-j.y)<radius+carLength){if((std::abs(std::cos(p.yaw))>.8)!=g.horizontal && std::abs(p.x-j.x)<radius-.1&&std::abs(p.y-j.y)<radius-.1)return true;}}return false;}
void CityTraffic::step(double dt,double egoFront,double egoSpeed){if(!(dt>0&&dt<=.1))throw std::runtime_error("Invalid traffic dt");std::vector<Car> next=cars_;for(size_t i=0;i<cars_.size();++i){auto c=cars_[i];auto&r=routes_[c.route];double gap=1e6,lv=0,limit=1e6;auto consider=[&](double g,double v){if(g<gap){gap=g;lv=v;}};for(auto&o:cars_)if(o.id!=c.id){double g=gapTo(c,routes_[o.route].sample(o.s),carLength);if(g>-carLength){consider(g,o.v);limit=std::min(limit,std::max(0.,g-.3));}}double eg=gapTo(c,{egoFront,0,0},egoLength_);if(eg>-egoLength_){consider(eg,egoSpeed);limit=std::min(limit,std::max(0.,eg-.3));}
 for(auto&g:r.gates){double d=distanceAhead(r,c.s,g.station);if(d<0||d>80)continue;if(!green(g.junction,g.horizontal,time_)||blocked(g,c.id,egoFront)){consider(d+.5,0);limit=std::min(limit,std::max(0.,d-.05));}}
 double target=doc_.targetKmh/3.6;auto p=r.sample(c.s),ahead=r.sample(c.s+8);if(std::abs(std::remainder(ahead.yaw-p.yaw,2*pi))>.3)target=std::min(target,5.0);double a=idm(c.v,target,gap,lv),v=std::max(0.,c.v+a*dt),ds=(c.v+v)*.5*dt;if(ds>limit){ds=limit;v=0;}auto&n=next[i];n.s+=ds;n.distance+=ds;n.v=v;n.a=(v-c.v)/dt;if(r.loop)n.s=std::fmod(n.s,r.length());else if(n.s>=r.length()){n.s=r.length();n.v=0;bool clear=true;auto entry=r.sample(0);if(dist(entry,{egoFront,0,0})<15)clear=false;for(auto&o:cars_)if(o.id!=c.id&&dist(entry,routes_[o.route].sample(o.s))<15)clear=false;for(size_t k=0;k<i;++k)if(dist(entry,routes_[next[k].route].sample(next[k].s))<15)clear=false;if(clear){n.s=0;n.v=target*.4;}}}cars_=std::move(next);time_+=dt;}
CitySnapshot CityTraffic::snapshot()const{CitySnapshot s;s.t=time_;for(auto&c:cars_){const auto&r=routes_[c.route];auto p=r.sample(c.s);auto q=r.sample(c.s+2.6);double steer=clamp(std::remainder(q.yaw-p.yaw,2*pi),-.55,.55);s.cars.push_back({p,c.v,c.a,c.id,c.distance,steer});}return s;}
CityLead CityTraffic::lead(double ego)const{CityLead l;for(auto&c:cars_){auto p=routes_[c.route].sample(c.s);if(std::abs(p.y)>1.2||std::cos(p.yaw)<.8||p.x<ego)continue;double g=p.x-ego-carLength;if(g<l.gap)l={true,p.x,g,c.v,c.a};}return l;}
double CityTraffic::signalGap(double ego)const{double gap=1e6;for(int j=3;j<=5;++j){auto p=junctions(doc_.layout)[j];double d=p.x-radius-ego;if(d>=0&&(!green(j,true,time_)||blocked({0,j,true},-1,ego)))gap=std::min(gap,d);}return gap;}
}
