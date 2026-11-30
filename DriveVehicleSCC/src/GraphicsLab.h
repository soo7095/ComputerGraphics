#pragma once
#include <QColor>
#include <functional>
class QWidget;
namespace scc {
struct Config;
// Presentation settings only. Applied to Scene actors/lights, never to physics.
struct GraphicsLabDrivingStyle {
 int representation=0;
 bool pbr=true, edges=false, fxaa=false;
 double metallic=.36, roughness=.34, opacity=1.0, keyLight=1.0, azimuth=-45.0;
};
using GraphicsLabApplyCallback=std::function<void(const GraphicsLabDrivingStyle&)>;
using GraphicsLabPaintCallback=std::function<void(const QColor&,double metallic,double roughness)>;
void openGraphicsLab(QWidget* parent,GraphicsLabApplyCallback applyToDriving={},
 GraphicsLabPaintCallback applyPaint={},QColor paint={},double metallic=.36,double roughness=.34,
 const Config* cityVehicle=nullptr);
}
