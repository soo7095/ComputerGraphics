#pragma once
#include <string>
#include <istream>
#include <vector>
namespace scc {
struct RoadXY {double x=0,y=0;};
enum class RoadKind {Straight, Arc, Bezier};
// One command continues from the previous command's endpoint. For Arc: a=point-on-arc;
// for Bezier: a,b=control points; in all cases end=end point.
struct RoadCommand {RoadKind kind=RoadKind::Straight;RoadXY a{},b{},end{};};
struct RoadGT {double s=0,x=0,y=0,heading=0,curvature=0;};
struct RoadProjection {double s=0,x=0,y=0,heading=0,curvature=0,crossTrack=0,distance=0;};
class RoadDocument {
 RoadXY origin_{};double width_=8.;std::vector<RoadCommand> commands_;
 std::vector<RoadGT> path_;
public:
 void setOrigin(RoadXY p){origin_=p;rebuild();}
 void setWidth(double w){width_=w;rebuild();}
 RoadXY origin()const{return origin_;}
 RoadXY endpoint()const{return commands_.empty()?origin_:commands_.back().end;}
 double width()const{return width_;}
 double length()const{return path_.empty()?0:path_.back().s;}
 const std::vector<RoadCommand>& commands()const{return commands_;}
 const std::vector<RoadGT>& path()const{return path_;}
 void add(RoadCommand c){commands_.push_back(c);try{rebuild();}catch(...){commands_.pop_back();rebuild();throw;}}
 void pop(){if(!commands_.empty())commands_.pop_back();rebuild();}
 void clear(){commands_.clear();rebuild();}
 void rebuild();
 RoadGT sample(double s)const;
 RoadProjection project(double x,double y)const;
 static RoadDocument read(std::istream& stream);
 static RoadDocument load(const std::string& file);
 static RoadDocument fromInline(const std::string& snapshot);
 std::string toInline()const;
 static RoadDocument fromTrajectory(const std::vector<RoadXY>& xy,double width=8,double spacing=1.5);
 static RoadDocument importTrajectoryCsv(const std::string& file,double width=8);
 void save(const std::string& file)const;
 void exportCsv(const std::string& file)const;
};
}
