#pragma once
#include <QString>
class vtkRenderer;
namespace scc {
// Rendering-only world. The road/vehicle physics coordinates remain exactly as v0.8.
// No controller state or physical friction coefficient is changed by this object.
struct WorldSettings {
 bool enabled=true, terrain=true, trees=true, barriers=true;
 bool skybox=false, imageBasedLighting=false;
 int treesPerSide=7;
 double terrainWidth=43.0, terrainRelief=1.1, roadShoulder=1.25;
 double treeOffset=12.5, worldBrightness=1.0;
 static WorldSettings load();
 void save()const;
 bool loadFile(const QString&path,QString*error=nullptr);
 bool saveFile(const QString&path,QString*error=nullptr)const;
};
class World {
public:
 // Adds mutually owned world props to both renderers. Rebuild/remove is owned by Scene.
 static void add(vtkRenderer*main,vtkRenderer*front,
                 double roadLength,double roadWidth,const WorldSettings&settings,
                 bool textures,bool pbr,bool environment);
 static bool bundledAssetsAvailable();
 static void addSky(vtkRenderer*,bool skybox,bool ibl);
 static void addCitySky(vtkRenderer*,int skyMode,bool ibl,double environmentGain);
};
}
