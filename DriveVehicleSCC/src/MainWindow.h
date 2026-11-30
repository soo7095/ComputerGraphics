#pragma once
#include <QMainWindow>
#include <QElapsedTimer>
#include <memory>
#include <map>
#include "Simulation.h"
#include "ConfigParts.h"
#include <array>
class QAction;class QCloseEvent;class QMenu;class QTimer;class QSlider;class QSplitter;class QDockWidget;class QTableWidget;class QLabel;class QComboBox;class QPushButton;class QCheckBox;class QTabWidget;class QVTKOpenGLNativeWidget;
namespace scc {
class Scene;class PlotWorkspace;class TestManager;
class MainWindow:public QMainWindow {
 std::unique_ptr<TestManager> testManager_;QPushButton*testManagerButton_=nullptr;QPushButton*analysisButton_=nullptr;QPushButton*controllerEditorButton_=nullptr;QPushButton*applyQuick_=nullptr;QLabel*controllerLabel_=nullptr;QLabel*perfLabel_=nullptr;QElapsedTimer perfClock_;int perfFrames_=0;Config defaults_,pending_;std::unique_ptr<Simulation> sim_;std::unique_ptr<Scene> scene_;std::map<std::string,QTableWidget*> tables_;PlotWorkspace* workspace_;QSlider*review_;QPushButton*play_;QTimer*reviewTimer_;QLabel*reviewLabel_;QSplitter*split_;QDockWidget*configDock_;QVTKOpenGLNativeWidget*vtk_;bool reviewing_=false;bool configWasVisible_=true;QTimer*timer_=nullptr;QLabel*status_,*metrics_,*mass_,*readout_;QPushButton *start_,*pause_,*reset_,*apply_,*load_,*save_,*keep_,*clear_,*csv_;QComboBox*speed_;QCheckBox*follow_;QTabWidget*tabs_;QElapsedTimer clock_,renderClock_,plotClock_;double budget_=0;bool dirty_=false,loading_=false;
 bool cityMode_=false;CityDocument cityDoc_=CityDocument::defaults();QAction* testModeAction_=nullptr;QAction* cityModeAction_=nullptr;
 void changeMode(bool);void applyCity(const CityDocument&);std::unique_ptr<Simulation> createRun(const Config&,bool,const CityDocument&)const;void installRun(std::unique_ptr<Simulation>);
 void showGraphicsLab();
 ConfigDocuments documents_;std::array<QString,4> filePaths_;QComboBox* fileScope_=nullptr;QLabel* fileLabel_=nullptr;QMenu* fileMenu_=nullptr;QPushButton* saveAs_=nullptr;
 Config collectRaw()const;Config collect()const;ConfigScope selectedScope()const;void updateFiles();bool confirmReplace(ConfigScope);bool saveDocument(ConfigScope,bool saveAs);void openDocument(ConfigScope);void newDocument(ConfigScope);bool restoreDraft(const Config&);void closeEvent(QCloseEvent*)override;
void fill(const Config&);void apply();void start();void pause();void reset();void advance();void display(bool force=false);void controls();void fail(const QString&);void saveCsv();void keep();void endReview();void reviewFrame(int);void playReview();void openTestManager();
 public:explicit MainWindow(const Config&,QWidget*parent=nullptr);~MainWindow()override;
};
}
