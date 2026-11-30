#pragma once
#include "City.h"
#include <functional>
class QWidget;
namespace scc {void openCityEditor(QWidget*,const CityDocument&,const std::function<void(const CityDocument&)>&);}
