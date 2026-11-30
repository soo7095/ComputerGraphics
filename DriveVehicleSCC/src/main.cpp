#include <QApplication>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>
#include <QMessageBox>
#include <QDir>
#include "MainWindow.h"
int main(int argc,char**argv){QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());QApplication app(argc,argv);try{auto path=argc>1?QString::fromLocal8Bit(argv[1]):QDir(QCoreApplication::applicationDirPath()).filePath("config/default.cfg");auto c=scc::Config::load(path.toStdString());scc::MainWindow w(c);w.show();return app.exec();}catch(const std::exception&e){QMessageBox::critical(nullptr,"Configuration error",QString::fromUtf8(e.what()));return 1;}}
