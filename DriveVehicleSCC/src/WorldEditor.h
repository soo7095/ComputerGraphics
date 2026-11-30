#pragma once
#include "World.h"
#include <functional>
class QWidget;
namespace scc {
// Small rendering-world editor: keeps the crowded main driving UI unchanged.
void openWorldEditor(QWidget*parent,const WorldSettings&initial,
                     const std::function<void(const WorldSettings&)>&onApply);
}
