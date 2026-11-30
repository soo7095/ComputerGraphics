#pragma once
#include <QWidget>
#include <QList>
#include <memory>
#include "PlotWidget.h"
class QTreeWidget;class QListWidget;class QVBoxLayout;class QSplitter;class QComboBox;class QCheckBox;class QLabel;class QLineEdit;class QDialog;
namespace scc {
struct SavedRun {QString name;Config config;std::vector<Sample> data;bool visible=true;int style=0;int generation=0;QString archiveId;};
class PlotWorkspace:public QWidget {
 QTreeWidget* browser_;QListWidget* runList_;QVBoxLayout* plotHost_;QWidget* staging_;QSplitter* grid_=nullptr;QComboBox* columns_;QCheckBox *linked_,*events_,*autoKeep_,*showCurrent_;QLabel* note_;QLineEdit* search_;std::vector<PlotWidget*> plots_;std::vector<std::unique_ptr<SavedRun>> saved_;const std::vector<Sample>* current_=nullptr;const Config* config_=nullptr;PlotWidget *max_=nullptr,*selected_=nullptr,*floating_=nullptr;int runCount_=0,generation_=0;QString currentArchiveId_;size_t archiveSampleCount_=0;std::optional<double> cursor_;bool refreshing_=false;bool plotsOnly_=false;QList<int> rowSizes_;std::vector<QList<int>> colSizes_;
 void rememberSizes();void buildBrowser();void refreshRuns();void rebuild();void defaults(bool full=true);void clearPlots();void configurePlot(PlotWidget*);void addPlot(int index=-1,PlotSpec spec={"Custom plot",{}});void remove(PlotWidget*);void toggleMax(PlotWidget*);void openSeparate(PlotWidget*);void saveLayout();void loadLayout();void setRange(PlotWidget*,std::optional<std::pair<double,double>>);void updateCursor(std::optional<double>);std::vector<RunView> views()const;void note(const QString&);void showRunConfig();
public:
 std::function<void(bool)> plotsOnlyChanged;std::function<void(double)> timeSelected;std::vector<RunView> analysisViews()const{return views();}void addWheelPlots(int wheel); explicit PlotWorkspace(QWidget* parent=nullptr);void setCurrent(const std::vector<Sample>*,const Config*);void updatePlots();void keep(bool automatic=false);void clearComparisons();void beforeReset();void afterReset(){++generation_;currentArchiveId_.clear();archiveSampleCount_=0;updateCursor(std::nullopt);}void setReviewCursor(double t){updateCursor(t);}void clearReviewCursor(){updateCursor(std::nullopt);}void restoreView();void markCurrentArchive(const QString&,size_t);bool importArchive(const QString& id,const QString& name,Config config,std::vector<Sample> data);
};
}
