#pragma once
#include "CityEditing.h"
#include <QVTKOpenGLNativeWidget.h>
#include <QPointF>
#include <vtkSmartPointer.h>
#include <functional>
#include <map>
#include <memory>
class vtkActor;class vtkRenderer;class vtkGenericOpenGLRenderWindow;class vtkPolyDataMapper;
namespace scc {
class CityRender;
class CityEditView final:public QVTKOpenGLNativeWidget {
 vtkSmartPointer<vtkGenericOpenGLRenderWindow> win_;
 vtkSmartPointer<vtkRenderer> ren_,scratch_;
 std::unique_ptr<CityRender> roads_;
 std::map<std::string,vtkSmartPointer<vtkPolyDataMapper>> library_;
 std::vector<vtkSmartPointer<vtkActor>> actors_;
 std::array<vtkSmartPointer<vtkActor>,3> handles_,lines_;
 vtkSmartPointer<vtkActor> outline_;
 CityDocument doc_;bool built_=false;int selected_=-1,dragAxis_=-1;EditMode mode_=EditMode::Move;bool snap_=false;
 CityObject dragStart_;QPointF start_,dir_;double pixelsPerUnit_=1;
 void loadLibrary();void rebuildRoads(const CityLayout&);void rebuildActors();void updateActor(int);void updateGizmo();void renderNow();
 QPointF project(double x,double y,double z)const;std::array<double,3> pivot()const;double handleLength()const;std::array<double,3> handleEnd(int axis)const;
 int pick(QPointF);bool groundPoint(QPointF,double&,double&)const;
protected:bool event(QEvent*)override;
public:
 explicit CityEditView(QWidget* parent=nullptr);~CityEditView() override;
 std::function<void(int)> selectRow;std::function<void(int,const CityObject&)> transformRow;std::function<void()> finishEdit;
 std::function<void(const std::string&,double,double)> dropAsset;
 void sync(const CityDocument&,int);void setMode(EditMode,bool);void focusSelection();void overview();
};
QString cityAssetFolder();
}
