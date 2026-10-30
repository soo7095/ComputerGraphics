#ifndef MAINWIDGET_H
#define MAINWIDGET_H

#include "geometryengine.h"

#include <QElapsedTimer>
#include <QMatrix4x4>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLWidget>
#include <QPointF>
#include <QQuaternion>
#include <QTimer>
#include <QVector2D>
#include <QVector3D>

class MainWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core
{
    Q_OBJECT

public:
    using QOpenGLWidget::QOpenGLWidget;
    ~MainWidget() override;
    QSize sizeHint() const override;

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

private:
    void initShaders();
    void initTextures();
    void initFloor();
    void startThrow();
    void animateThrow();
    void stepPhysics(float dt);
    void resetDice();

    float supportHeight() const;
    int topFace() const;
    int pickFace(const QPointF &screenPoint) const;
    QMatrix4x4 viewMatrix() const;
    QMatrix4x4 modelViewProjection() const;

    QOpenGLShaderProgram program;
    QOpenGLShaderProgram floorProgram;
    GeometryEngine *geometries = nullptr;
    QOpenGLTexture *texture = nullptr;
    QMatrix4x4 projection;

    GLuint floorVao = 0;
    GLuint floorVbo = 0;

    QVector2D lastMousePosition;
    QPointF pressPosition;
    bool dragged = false;

    // World-space rigid body state: cube side length 2, mass 1.
    QQuaternion rotation;
    QVector3D dicePosition = QVector3D(0.f, 0.f, 0.f);
    QVector3D linearVelocity;
    QVector3D angularVelocity; // radians / second in WORLD coordinates

    QTimer animationTimer;
    QElapsedTimer frameClock;
    float accumulator = 0.f;
    float settleSeconds = 0.f;
    bool throwing = false;
    int selectedFace = -1;
};

#endif // MAINWIDGET_H
