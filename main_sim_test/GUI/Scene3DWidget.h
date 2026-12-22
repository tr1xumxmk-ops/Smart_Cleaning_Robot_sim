#pragma once

#include "../Core/Room.h"
#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLShaderProgram>
#include <QPoint>
#include <vector>
#include <array>
#include "MeshVertex.h"

class Scene3DWidget final : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
public:
    explicit Scene3DWidget(QWidget* parent = nullptr);
    ~Scene3DWidget() override;

    void setRoomIndex(int index);
    void setDirtPatches(const std::vector<DirtPatch>& patches);
    void setRobotPosition(double x, double y);
    void resetCamera();

protected:
    void initializeGL() override;
    void resizeGL(int width, int height) override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

public:
    using Vertex = MeshVertex;

private:
    void buildRoom(std::vector<Vertex>& vertices) const;
    void buildRobot(std::vector<Vertex>& vertices) const;
    void buildDirt(std::vector<Vertex>& vertices) const;

    std::array<std::vector<Vertex>, 6> roomGeometry_;
    int roomIndex_ = 0;
    std::vector<DirtPatch> dirtPatches_;
    double robotX_ = 6.0;
    double robotY_ = 0.7;
    float yaw_ = -56.0f;
    float pitch_ = 33.0f;
    float distance_ = 16.5f;
    QPoint lastMouse_;
    bool dragging_ = false;
    bool initialized_ = false;

    QOpenGLShaderProgram shader_;
    QOpenGLBuffer vbo_{QOpenGLBuffer::VertexBuffer};
    QOpenGLVertexArrayObject vao_;
};
