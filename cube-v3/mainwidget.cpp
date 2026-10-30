#include "mainwidget.h"
#include <QDebug>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QOpenGLContext>
#include <QPainter>
#include <QRandomGenerator>
#include <QVector4D>
#include <QVector3D>
#include <algorithm>
#include <cmath>
#include <limits>

static int g_windowWidth = 512;
static int g_windowHeight = 512;
static constexpr float kThrowSeconds = 2.2f;

// Face indices match geometryengine.cpp: +Z,+X,-Z,-X,-Y,+Y.
static const QVector3D kNormals[6] = {
    {0,0,1}, {1,0,0}, {0,0,-1}, {-1,0,0}, {0,-1,0}, {0,1,0}
};

// UV mapping in geometryengine.cpp against cube.png (row order: 1 2 3 / 4 5 6).
// Geometry face order: +Z, +X, -Z, -X, -Y, +Y.
static constexpr int kDiceValueByFace[6] = {4, 1, 3, 6, 5, 2};

// Generate a random 3D rotation axis (avoid a nearly-zero vector).
static QVector3D randomThrowAxis()
{
    auto *rng = QRandomGenerator::global();
    QVector3D axis;
    do {
        axis = QVector3D(
            float(2.0 * rng->generateDouble() - 1.0),
            float(2.0 * rng->generateDouble() - 1.0),
            float(2.0 * rng->generateDouble() - 1.0));
    } while (axis.lengthSquared() < 0.05f);
    return axis.normalized();
}


QSize MainWidget::sizeHint() const { return QSize(g_windowWidth, g_windowHeight); }

MainWidget::~MainWidget()
{
    animationTimer.stop();
    if (context()) {
        makeCurrent();
        delete texture;
        delete geometries;
        doneCurrent();
    }
}

void MainWidget::mousePressEvent(QMouseEvent *e)
{
    setFocus();
    pressPosition = e->position();
    lastMousePosition = QVector2D(e->position());
    dragged = false;
}

void MainWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (!(e->buttons() & Qt::LeftButton) || throwing) return;
    QVector2D pos(e->position());
    QVector2D diff = pos - lastMousePosition;
    lastMousePosition = pos;
    if ((e->position() - pressPosition).manhattanLength() > 5) dragged = true;
    if (!dragged || diff.isNull()) return;
    const QVector3D axis(diff.y(), diff.x(), 0.0f);
    const float angle = diff.length() * 0.5f;
    rotation = (QQuaternion::fromAxisAndAngle(axis.normalized(), angle) * rotation).normalized();
    update();
}

void MainWidget::mouseReleaseEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton && !dragged && !throwing) {
        selectedFace = pickFace(e->position());
        update();
    }
}

void MainWidget::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat()) startThrow();
    else if (e->key() == Qt::Key_R) {
        animationTimer.stop(); throwing = false;
        rotation = QQuaternion(); selectedFace = -1; update();
    } else QOpenGLWidget::keyPressEvent(e);
}

void MainWidget::startThrow()
{
    if (throwing) return;
    throwing = true;
    selectedFace = -1;
    throwStart = rotation;

    auto *rng = QRandomGenerator::global();

    // New axes and independent signed angular excursions on EVERY throw.
    throwAxisA = randomThrowAxis();
    do {
        throwAxisB = randomThrowAxis();
    } while (std::abs(QVector3D::dotProduct(throwAxisA, throwAxisB)) > 0.90f);

    const float signA = rng->bounded(2) == 0 ? -1.0f : 1.0f;
    const float signB = rng->bounded(2) == 0 ? -1.0f : 1.0f;
    throwAngleA = signA * float(720 + rng->bounded(721)); // 720 .. 1440 degrees
    throwAngleB = signB * float(360 + rng->bounded(721)); // 360 .. 1080 degrees

    throwClock.start();
    if (!animationTimer.isActive()) {
        connect(&animationTimer, &QTimer::timeout,
                this, &MainWidget::animateThrow, Qt::UniqueConnection);
        animationTimer.start(16);
    }
}

void MainWidget::animateThrow()
{
    const float t = std::clamp(
        float(throwClock.elapsed()) / (kThrowSeconds * 1000.0f), 0.0f, 1.0f);

    // Two independent ease-out curves: fast at first, gradually slower.
    // No slerp to a chosen face, correction rotation, or end-of-throw snap.
    const float uA = 1.0f - std::pow(1.0f - t, 3.0f);
    const float uB = 1.0f - std::pow(1.0f - t, 2.5f);

    rotation = (
        QQuaternion::fromAxisAndAngle(throwAxisB, throwAngleB * uB) *
        QQuaternion::fromAxisAndAngle(throwAxisA, throwAngleA * uA) *
        throwStart).normalized();

    if (t >= 1.0f) {
        // Keep exactly the orientation reached by the random tumble.
        throwing = false;
        animationTimer.stop();
    }
    update();
}

int MainWidget::topFace() const
{
    int best = 0;
    float highest = -std::numeric_limits<float>::infinity();
    for (int i=0; i<6; ++i) {
        const float dot = QVector3D::dotProduct(rotation.rotatedVector(kNormals[i]), QVector3D(0,1,0));
        if (dot > highest) { highest = dot; best = i; }
    }
    return best;
}

QMatrix4x4 MainWidget::modelViewProjection() const
{
    QMatrix4x4 model;
    model.rotate(rotation);
    QMatrix4x4 camera;
    camera.translate(0.f,0.f,5.f);
    return projection * camera.inverted() * model;
}

int MainWidget::pickFace(const QPointF &screenPoint) const
{
    if (width() <= 0 || height() <= 0) return -1;
    bool ok = false;
    const QMatrix4x4 inv = modelViewProjection().inverted(&ok);
    if (!ok) return -1;
    const float x = 2.f * float(screenPoint.x()) / float(width()) - 1.f;
    const float y = 1.f - 2.f * float(screenPoint.y()) / float(height());
    QVector4D a = inv * QVector4D(x,y,-1.f,1.f);
    QVector4D b = inv * QVector4D(x,y, 1.f,1.f);
    if (std::abs(a.w()) < 1e-7f || std::abs(b.w()) < 1e-7f) return -1;
    const QVector3D origin = (a / a.w()).toVector3D();
    const QVector3D end = (b / b.w()).toVector3D();
    const QVector3D direction = (end-origin).normalized();
    float closest = std::numeric_limits<float>::infinity();
    int picked = -1;
    for (int i=0; i<6; ++i) {
        const QVector3D n = kNormals[i];
        const float denom = QVector3D::dotProduct(n,direction);
        if (denom >= -1e-6f) continue; // front-facing faces only
        const float t = (1.f-QVector3D::dotProduct(n,origin))/denom;
        if (t <= 0.f || t >= closest) continue;
        const QVector3D hit = origin + t*direction;
        if (std::abs(hit.x()) > 1.0001f || std::abs(hit.y()) > 1.0001f || std::abs(hit.z()) > 1.0001f) continue;
        closest = t;
        picked = i;
    }
    return picked;
}

void MainWidget::initializeGL()
{
    if (!initializeOpenGLFunctions()) qFatal("Failed to initialize OpenGL 3.3 Core functions");
    glClearColor(0,0,0,1);
    initShaders();
    initTextures();
    geometries = new GeometryEngine;
    setFocusPolicy(Qt::StrongFocus);
}

void MainWidget::initShaders()
{
    if (!program.addShaderFromSourceFile(QOpenGLShader::Vertex, ":/vshader.glsl"))
        qFatal("Vertex shader compilation failed: %s", qPrintable(program.log()));
    if (!program.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/fshader.glsl"))
        qFatal("Fragment shader compilation failed: %s", qPrintable(program.log()));
    if (!program.link() || !program.bind())
        qFatal("Shader program link/bind failed: %s", qPrintable(program.log()));
}

void MainWidget::initTextures()
{
    texture = new QOpenGLTexture(QImage(":/cube.png").flipped());
    texture->setMinificationFilter(QOpenGLTexture::Nearest);
    texture->setMagnificationFilter(QOpenGLTexture::Linear);
    texture->setWrapMode(QOpenGLTexture::Repeat);
}

void MainWidget::resizeGL(int w, int h)
{
    g_windowWidth = w; g_windowHeight = h;
    projection.setToIdentity();
    projection.perspective(45.f, float(w)/float(h ? h : 1), 3.f, 7.f);
}

void MainWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    texture->bind();
    program.bind();
    program.setUniformValue("mvp_matrix", modelViewProjection());
    program.setUniformValue("cube_texture", 0);
    geometries->drawCubeGeometry(&program);
    // HUD shows actual dice pip counts, not mesh face indices.
    QPainter painter(this);
    painter.setPen(Qt::white);
    painter.drawText(12, 24, "SPACE: Throw   R: Reset   Drag: Rotate   Click: Pick face");

    const int topID = topFace();
    painter.drawText(12, 45, throwing
        ? QString("Rolling...")
        : QString("Top Dice Value: %1").arg(kDiceValueByFace[topID]));

    painter.drawText(12, 66, selectedFace < 0
        ? QString("Selected Dice Value: none")
        : QString("Selected Dice Value: %1").arg(kDiceValueByFace[selectedFace]));
}
