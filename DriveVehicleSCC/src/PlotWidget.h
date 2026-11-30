#pragma once
#include <QWidget>
#include <QString>
#include <QPointF>
#include <QRectF>
#include <functional>
#include <optional>
#include "SignalRegistry.h"
class QMouseEvent;class QWheelEvent;class QDragEnterEvent;class QDropEvent;class QContextMenuEvent;class QDragMoveEvent;
namespace scc {
struct PlotSpec {QString title;std::vector<std::string> ids;std::vector<std::string> hidden;bool autoY=true;double ymin=0,ymax=1,y2min=0,y2max=1;};
struct RunView {const std::vector<Sample>* data=nullptr;const Config* config=nullptr;QString name;bool current=false;int style=0;};
class PlotWidget:public QWidget {
 PlotSpec spec_;std::vector<RunView> runs_;std::optional<std::pair<double,double>> x_;std::optional<double> cursor_;bool events_=true;QRectF graph_;QPointF press_{0,10000};bool dragging_=false,selecting_=false;double dragLo_=0,dragHi_=1;double displayedLo_[2]={0,0},displayedHi_[2]={1,1};std::vector<std::pair<QRectF,std::string>> legend_;
 double maxTime()const;std::pair<double,double> xrange()const;double timeAt(double)const;void changeX(double,double);void menuAt(const QPoint&);void statistics();
public:
 std::function<void(PlotWidget*)> maximize,removePlot,detach,insertBefore,insertAfter;
 std::function<void(PlotWidget*,PlotWidget*)> swapPlots;
 std::function<void(PlotWidget*,const std::string&,bool)> insertSignalPlot;
 std::function<void(PlotWidget*,std::optional<std::pair<double,double>>)> xChanged;
 std::function<void(std::optional<double>)> cursorChanged;
 std::function<void(double)> timeSelected;
 std::function<void(const QString&)> notify;
 explicit PlotWidget(PlotSpec,QWidget* parent=nullptr);
 const PlotSpec& spec()const{return spec_;}void setSpec(PlotSpec s){spec_=std::move(s);update();}
 void setRuns(std::vector<RunView> r){runs_=std::move(r);update();}void setX(std::optional<std::pair<double,double>> x){x_=x;update();}auto x()const{return x_;}void setCursor(std::optional<double> c){cursor_=c;update();}void setEvents(bool e){events_=e;update();}
 bool addSignal(const std::string& id);void autoscale(){x_.reset();spec_.autoY=true;update();}
protected:void paintEvent(QPaintEvent*)override;void mouseDoubleClickEvent(QMouseEvent*)override;void mousePressEvent(QMouseEvent*)override;void mouseMoveEvent(QMouseEvent*)override;void mouseReleaseEvent(QMouseEvent*)override;void wheelEvent(QWheelEvent*)override;void leaveEvent(QEvent*)override;void dragEnterEvent(QDragEnterEvent*)override;void dragMoveEvent(QDragMoveEvent*)override;void dropEvent(QDropEvent*)override;void contextMenuEvent(QContextMenuEvent*)override;
};
}
