#include "RunSort.h"
#include <algorithm>
#include <limits>
#include <vector>
#include <iostream>
int main(){double nan=std::numeric_limits<double>::quiet_NaN(),inf=std::numeric_limits<double>::infinity();
 for(bool descending:{false,true}){std::vector<double> v={10.,.28148,nan,2.,.28141,-2.,inf,0.};std::sort(v.begin(),v.end(),[=](double a,double b){return descending?scc::runMetricLess(b,a,true):scc::runMetricLess(a,b,false);});
 const std::vector<double> expected=descending?std::vector<double>{10.,2.,.28148,.28141,0.,-2.}:std::vector<double>{-2.,0.,.28141,.28148,2.,10.};
 for(size_t i=0;i<expected.size();++i)if(v[i]!=expected[i])return 1;
 for(size_t i=expected.size();i<v.size();++i)if(std::isfinite(v[i]))return 2;
 }std::cout<<"Numeric sort: both orders, ties at display precision, negative values, unavailable values PASS\n";}
