#include "mainwidget.h"

#include <QDebug>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QOpenGLContext>
#include <QPainter>
#include <QRandomGenerator>
#include <QVector4D>

#include <algorithm>
#include <cmath>
#include <limits>

static int g_windowWidth = 512;
static int g_windowHeight = 512;

namespace {
constexpr float kFloorY = -1.0f;
constexpr float kGravity = -9.81f;
constexpr float kFixedDt = 1.0f / 120.0f;
constexpr float kInverseInertia = 1.5f; // solid cube, side = 2, mass = 1
constexpr float kPiToDegrees = 57.29577951308232f;

// GeometryEngine face order: +Z, +X, -Z, -X, -Y, +Y.
const QVector3D kNormals[6] = {
    {0.f, 0.f, 1.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, -1.f},
    {-1.f, 0.f, 0.f}, {0.f, -1.f, 0.f}, {0.f, 1.f, 0.f}
};
// cube.png UV mapping -> visible pip value for each face index.
constexpr int kDiceValueByFace[6] = {4, 1, 3, 6, 5, 2};

float randomBetween(float lo, float hi)
{
    return lo + (hi - lo) * float(QRandomGenerator::global()->generateDouble());
}

QVector3D randomDirection()
{
    QVector3D a;
    do {
        a = QVector3D(randomBetween(-1.f, 1.f),
                      randomBetween(-1.f, 1.f),
                      randomBetween(-1.f, 1.f));
    } while (a.lengthSquared() < 0.05f);
    return a.normalized();
}

QVector3D cubeVertex(int i)
{
    return QVector3D((i & 1) ? 1.f : -1.f,
                     (i & 2) ? 1.f : -1.f,
                     (i & 4) ? 1.f : -1.f);
}
} // namespace

QSize MainWidget::sizeHint() const
{
    return QSize(g_windowWidth, g_windowHeight);
}

MainWidget::~MainWidget()
{
    animationTimer.stop();
    if (context()) {
        makeCurrent();
        if (floorVao) glDeleteVertexArrays(1, &floorVao);
        if (floorVbo) glDeleteBuffers(1, &floorVbo);
        delete texture;
        delete geometries;
        doneCurrent();
    }
}

void MainWidget::mousePressEvent(QMouseEvent *event)
{
    setFocus();
    pressPosition = event->position();
    lastMousePosition = QVector2D(event->position());
    dragged = false;
}

void MainWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!(event->buttons() & Qt::LeftButton) || throwing)
        return;

    const QVector2D pos(event->position());
    const QVector2D diff = pos - lastMousePosition;
    lastMousePosition = pos;
    if ((event->position() - pressPosition).manhattanLength() > 5)
        dragged = true;
    if (!dragged || diff.isNull())
        return;

    const QVector3D axis(diff.y(), diff.x(), 0.f);
    const float angleDegrees = diff.length() * 0.5f;
    rotation = (QQuaternion::fromAxisAndAngle(axis.normalized(), angleDegrees)
                * rotation).normalized();

    // A manually rotated cube must not clip through the ground.
    dicePosition.setY(kFloorY + supportHeight());
    update();
}

void MainWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && !dragged && !throwing) {
        selectedFace = pickFace(event->position());
        update();
    }
}

void MainWidget::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat()) {
        startThrow();
    } else if (event->key() == Qt::Key_R) {
        resetDice();
    } else {
        QOpenGLWidget::keyPressEvent(event);
    }
}

float MainWidget::supportHeight() const
{
    // Half the vertical extent of the rotated cube.  All 8 corners stay
    // above the floor if centerY >= floorY + supportHeight().
    const QVector3D upInLocal = rotation.conjugated().rotatedVector(QVector3D(0, 1, 0));
    return std::abs(upInLocal.x()) + std::abs(upInLocal.y()) + std::abs(upInLocal.z());
}

void MainWidget::resetDice()
{
    animationTimer.stop();
    throwing = false;
    accumulator = 0.f;
    settleSeconds = 0.f;
    rotation = QQuaternion();
    dicePosition = QVector3D(0.f, kFloorY + 1.f, 0.f);
    linearVelocity = QVector3D();
    angularVelocity = QVector3D();
    selectedFace = -1;
    update();
}

void MainWidget::startThrow()
{
    if (throwing)
        return;

    // Reuse the current orientation and begin from the ground, not from
    // an arbitrary orientation chosen as the final target.
    dicePosition.setY(kFloorY + supportHeight() + 0.03f);
    linearVelocity = QVector3D(randomBetween(-1.8f, 1.8f),
                               randomBetween(5.0f, 6.5f),
                               randomBetween(-1.4f, 1.4f));
    angularVelocity = randomDirection() * randomBetween(8.f, 15.f);
    selectedFace = -1;
    throwing = true;
    accumulator = 0.f;
    settleSeconds = 0.f;
    frameClock.start();
    if (!animationTimer.isActive()) {
        connect(&animationTimer, &QTimer::timeout,
                this, &MainWidget::animateThrow, Qt::UniqueConnection);
        animationTimer.start(16);
    }
    update();
}

void MainWidget::animateThrow()
{
    // Accumulate real elapsed time but integrate in small fixed steps.
    // This avoids contact instability due to irregular GUI frame times.
    const float elapsed = std::clamp(float(frameClock.restart()) * 0.001f, 0.f, 0.05f);
    accumulator += elapsed;
    while (accumulator >= kFixedDt && throwing) {
        stepPhysics(kFixedDt);
        accumulator -= kFixedDt;
    }
    update();
}

void MainWidget::stepPhysics(float dt)
{
    const QVector3D up(0.f, 1.f, 0.f);

    // Semi-implicit Euler integration of linear and angular motion.
    linearVelocity += QVector3D(0.f, kGravity, 0.f) * dt;
    linearVelocity *= std::exp(-0.09f * dt);  // mild air resistance
    angularVelocity *= std::exp(-0.12f * dt);
    dicePosition += linearVelocity * dt;

    const float angularSpeed = angularVelocity.length();
    if (angularSpeed > 0.00001f) {
        const QQuaternion delta = QQuaternion::fromAxisAndAngle(
            angularVelocity / angularSpeed, angularSpeed * dt * kPiToDegrees);
        rotation = (delta * rotation).normalized();
    }

    bool touchingFloor = false;

    // Normal and friction impulses are applied at the 8 cube vertices.
    // Because the cube is uniform, its inertia tensor is spherical: I=2/3.
    for (int iteration = 0; iteration < 8; ++iteration) {
        for (int i = 0; i < 8; ++i) {
            const QVector3D r = rotation.rotatedVector(cubeVertex(i));
            const float depth = kFloorY - (dicePosition.y() + r.y());
            if (depth < -0.012f)
                continue;
            touchingFloor = true;

            QVector3D contactVelocity = linearVelocity + QVector3D::crossProduct(angularVelocity, r);
            const float vn = QVector3D::dotProduct(contactVelocity, up);
            const QVector3D rn = QVector3D::crossProduct(r, up);
            const float denom = 1.f + kInverseInertia * rn.lengthSquared();

            // Rebound only for substantial impacts, not resting contact.
            const float restitution = vn < -0.85f ? 0.16f : 0.f;
            const float bias = std::min(0.9f,
                0.13f * std::max(0.f, depth - 0.003f) / dt);
            const float normalImpulse = std::max(0.f,
                (-(1.f + restitution) * vn + bias) / denom);
            if (normalImpulse <= 0.f)
                continue;

            const QVector3D Jn = up * normalImpulse;
            linearVelocity += Jn;
            angularVelocity += kInverseInertia * QVector3D::crossProduct(r, Jn);

            // Coulomb friction: reduce sliding at the contact point.
            contactVelocity = linearVelocity + QVector3D::crossProduct(angularVelocity, r);
            const QVector3D tangential = contactVelocity - QVector3D::dotProduct(contactVelocity, up) * up;
            const float tangentSpeed = tangential.length();
            if (tangentSpeed > 1e-5f) {
                const QVector3D tangentDir = tangential / tangentSpeed;
                const QVector3D rt = QVector3D::crossProduct(r, tangentDir);
                const float tangentDenom = 1.f + kInverseInertia * rt.lengthSquared();
                const float jt = std::min(tangentSpeed / tangentDenom, 0.8f * normalImpulse);
                const QVector3D Jt = -tangentDir * jt;
                linearVelocity += Jt;
                angularVelocity += kInverseInertia * QVector3D::crossProduct(r, Jt);
            }
        }
    }

    // Remove tiny position penetrations after the impulse solver.
    float lowestY = std::numeric_limits<float>::infinity();
    for (int i = 0; i < 8; ++i) {
        const QVector3D r = rotation.rotatedVector(cubeVertex(i));
        lowestY = std::min(lowestY, dicePosition.y() + r.y());
    }
    if (lowestY < kFloorY)
        dicePosition.setY(dicePosition.y() + kFloorY - lowestY);

    if (touchingFloor) {
        // Losses from the ground dissipate small remaining rotations.
        const float drag = std::exp(-1.1f * dt);
        angularVelocity *= drag;
        linearVelocity.setX(linearVelocity.x() * drag);
        linearVelocity.setZ(linearVelocity.z() * drag);
    }

    // Halt only after the dice *physically* reaches a stable, near-face-flat
    // resting pose.  No orientation lerp/slerp, face targeting or snapping.
    float bestAlignment = 0.f;
    for (const QVector3D &normal : kNormals) {
        bestAlignment = std::max(bestAlignment,
            QVector3D::dotProduct(rotation.rotatedVector(normal), up));
    }
    const bool stable = touchingFloor
                     && bestAlignment > 0.995f
                     && linearVelocity.length() < 0.12f
                     && angularVelocity.length() < 0.13f;
    settleSeconds = stable ? settleSeconds + dt : 0.f;
    if (settleSeconds > 0.35f) {
        throwing = false;
        animationTimer.stop();
        linearVelocity = QVector3D();
        angularVelocity = QVector3D();
        dicePosition.setY(kFloorY + supportHeight());
    }
}

int MainWidget::topFace() const
{
    int best = 0;
    float highest = -std::numeric_limits<float>::infinity();
    for (int i = 0; i < 6; ++i) {
        const float dot = QVector3D::dotProduct(
            rotation.rotatedVector(kNormals[i]), QVector3D(0.f, 1.f, 0.f));
        if (dot > highest) {
            highest = dot;
            best = i;
        }
    }
    return best;
}

QMatrix4x4 MainWidget::viewMatrix() const
{
    // Slightly elevated oblique camera: the ground is visible.
    QMatrix4x4 view;
    view.lookAt(QVector3D(4.0f, 4.8f, 9.0f),
                QVector3D(0.f, 0.35f, 0.f),
                QVector3D(0.f, 1.f, 0.f));
    return view;
}

QMatrix4x4 MainWidget::modelViewProjection() const
{
    QMatrix4x4 model;
    model.translate(dicePosition);
    model.rotate(rotation);
    return projection * viewMatrix() * model;
}

int MainWidget::pickFace(const QPointF &screenPoint) const
{
    if (width() <= 0 || height() <= 0) return -1;
    bool ok = false;
    const QMatrix4x4 inv = modelViewProjection().inverted(&ok);
    if (!ok) return -1;

    const float x = 2.f * float(screenPoint.x()) / float(width()) - 1.f;
    const float y = 1.f - 2.f * float(screenPoint.y()) / float(height());
    QVector4D a = inv * QVector4D(x, y, -1.f, 1.f);
    QVector4D b = inv * QVector4D(x, y,  1.f, 1.f);
    if (std::abs(a.w()) < 1e-7f || std::abs(b.w()) < 1e-7f) return -1;
    const QVector3D origin = (a / a.w()).toVector3D();
    const QVector3D end = (b / b.w()).toVector3D();
    const QVector3D direction = (end - origin).normalized();

    float closest = std::numeric_limits<float>::infinity();
    int picked = -1;
    for (int i = 0; i < 6; ++i) {
        const QVector3D n = kNormals[i];
        const float denom = QVector3D::dotProduct(n, direction);
        if (denom >= -1e-6f) continue;
        const float t = (1.f - QVector3D::dotProduct(n, origin)) / denom;
        if (t <= 0.f || t >= closest) continue;
        const QVector3D hit = origin + t * direction;
        if (std::abs(hit.x()) > 1.0001f || std::abs(hit.y()) > 1.0001f
            || std::abs(hit.z()) > 1.0001f) continue;
        closest = t;
        picked = i;
    }
    return picked;
}

void MainWidget::initializeGL()
{
    if (!initializeOpenGLFunctions())
        qFatal("Failed to initialize OpenGL 3.3 Core functions");
    glClearColor(0.075f, 0.09f, 0.12f, 1.f);

    initShaders();
    initTextures();
    geometries = new GeometryEngine;
    initFloor();
    setFocusPolicy(Qt::StrongFocus);
    resetDice();
}

void MainWidget::initShaders()
{
    if (!program.addShaderFromSourceFile(QOpenGLShader::Vertex, ":/vshader.glsl"))
        qFatal("Vertex shader compilation failed: %s", qPrintable(program.log()));
    if (!program.addShaderFromSourceFile(QOpenGLShader::Fragment, ":/fshader.glsl"))
        qFatal("Fragment shader compilation failed: %s", qPrintable(program.log()));
    if (!program.link())
        qFatal("Shader program link failed: %s", qPrintable(program.log()));
}

void MainWidget::initTextures()
{
    texture = new QOpenGLTexture(QImage(":/cube.png").flipped());
    texture->setMinificationFilter(QOpenGLTexture::Nearest);
    texture->setMagnificationFilter(QOpenGLTexture::Linear);
    texture->setWrapMode(QOpenGLTexture::Repeat);
}

void MainWidget::initFloor()
{
    // Separate minimal shader for the floor. Original dice shaders remain untouched.
    const char *floorVertex = R"GLSL(
#version 330 core
layout(location=0) in vec3 a_position;
uniform mat4 mvp_matrix;
out vec2 v_worldXZ;
void main() {
    v_worldXZ = a_position.xz;
    gl_Position = mvp_matrix * vec4(a_position, 1.0);
}
)GLSL";
    const char *floorFragment = R"GLSL(
#version 330 core
in vec2 v_worldXZ;
out vec4 fragColor;
void main() {
    vec2 cell = abs(fract(v_worldXZ) - 0.5);
    vec2 d = fwidth(v_worldXZ);
    float lines = max(smoothstep(0.47 - d.x, 0.50, cell.x),
                      smoothstep(0.47 - d.y, 0.50, cell.y));
    // A subtle checker/grid surface to reveal depth and ground contact.
    float checker = mod(floor(v_worldXZ.x) + floor(v_worldXZ.y), 2.0);
    vec3 ground = mix(vec3(0.16, 0.19, 0.23), vec3(0.19, 0.22, 0.26), checker);
    fragColor = vec4(mix(ground, vec3(0.29, 0.35, 0.41), lines * 0.30), 1.0);
}
)GLSL";
    if (!floorProgram.addShaderFromSourceCode(QOpenGLShader::Vertex, floorVertex))
        qFatal("Floor vertex shader failed: %s", qPrintable(floorProgram.log()));
    if (!floorProgram.addShaderFromSourceCode(QOpenGLShader::Fragment, floorFragment))
        qFatal("Floor fragment shader failed: %s", qPrintable(floorProgram.log()));
    if (!floorProgram.link())
        qFatal("Floor shader link failed: %s", qPrintable(floorProgram.log()));

    constexpr float extent = 10.f;
    const float verts[] = {
        -extent, kFloorY, -extent,  -extent, kFloorY,  extent,   extent, kFloorY,  extent,
        -extent, kFloorY, -extent,   extent, kFloorY,  extent,   extent, kFloorY, -extent
    };
    glGenVertexArrays(1, &floorVao);
    glGenBuffers(1, &floorVbo);
    glBindVertexArray(floorVao);
    glBindBuffer(GL_ARRAY_BUFFER, floorVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void MainWidget::resizeGL(int w, int h)
{
    g_windowWidth = w;
    g_windowHeight = h;
    projection.setToIdentity();
    projection.perspective(45.f, float(w) / float(h ? h : 1), 0.1f, 60.f);
}

void MainWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // Floor first, tested against the cube using the same depth buffer.
    glDisable(GL_CULL_FACE);
    floorProgram.bind();
    floorProgram.setUniformValue("mvp_matrix", projection * viewMatrix());
    glBindVertexArray(floorVao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    floorProgram.release();

    glEnable(GL_CULL_FACE);
    texture->bind();
    program.bind();
    program.setUniformValue("mvp_matrix", modelViewProjection());
    program.setUniformValue("cube_texture", 0);
    geometries->drawCubeGeometry(&program);
    program.release();

    QPainter painter(this);
    painter.setPen(Qt::white);
    painter.drawText(12, 24, "SPACE: Throw   R: Reset   Drag: Rotate   Click: Pick face");
    painter.drawText(12, 45, throwing
        ? QString("Rolling / bouncing...")
        : QString("Top Dice Value: %1").arg(kDiceValueByFace[topFace()]));
    painter.drawText(12, 66, selectedFace < 0
        ? QString("Selected Dice Value: none")
        : QString("Selected Dice Value: %1").arg(kDiceValueByFace[selectedFace]));
}
