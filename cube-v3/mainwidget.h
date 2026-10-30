#ifndef MAINWIDGET_H
#define MAINWIDGET_H

#include "geometryengine.h"
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QMatrix4x4>
#include <QQuaternion>
#include <QVector2D>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QElapsedTimer>
#include <QTimer>
#include <QPointF>

class MainWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT
public:
    using QOpenGLWidget::QOpenGLWidget;
    ~MainWidget();
    QSize sizeHint() const override;
protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;
    void initShaders();
    void initTextures();
private:
    void startThrow();
    void animateThrow();
    int topFace() const;
    int pickFace(const QPointF &screenPoint) const;
    QMatrix4x4 modelViewProjection() const;
    QOpenGLShaderProgram program;
    GeometryEngine *geometries = nullptr;
    QOpenGLTexture *texture = nullptr;
    QMatrix4x4 projection;
    QVector2D lastMousePosition;
    QPointF pressPosition;
    bool dragged = false;
    QQuaternion rotation;
    QTimer animationTimer;
    QElapsedTimer throwClock;
    QQuaternion throwStart;
    QVector3D throwAxisA;
    QVector3D throwAxisB;
    float throwAngleA = 0.0f;
    float throwAngleB = 0.0f;
    bool throwing = false;
    int selectedFace = -1;
};
#endif
