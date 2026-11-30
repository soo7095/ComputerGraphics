#pragma once
#include <cmath>
namespace scc {
// Qt reverses operator< for descending sorting. Reverse only the missing-value
// rank in that case to keep unavailable metrics after all finite metrics.
inline bool runMetricLess(double a,double b,bool descending){
 const bool af=std::isfinite(a),bf=std::isfinite(b);
 if(af!=bf)return descending?!af:af;
 return af&&a<b;
}
}
