#pragma once
#include "City.h"
namespace scc {
enum class EditMode {Move, Rotate, Scale};
CityObject editTransform(const CityObject&,EditMode,int axis,double delta,double snap=0);
std::string assetCategory(const std::string&);
CityDocument districtCity(CityLayout layout={});
CityDocument carlaDistrictCity(CityLayout layout={});
CityDocument carlaExpandedCity(CityLayout layout={});
class CityEditHistory {
 std::vector<CityDocument> states_;std::size_t cursor_=0;
public:
 explicit CityEditHistory(const CityDocument&);
 const CityDocument& current() const{return states_[cursor_];}
 bool canUndo()const{return cursor_>0;}
 bool canRedo()const{return cursor_+1<states_.size();}
 bool commit(const CityDocument&);
 const CityDocument& undo();const CityDocument& redo();
};
}
