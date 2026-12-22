#include "Scene3DWidget.h"
#include "MeshAssetLoader.h"

#include <QMouseEvent>
#include <QWheelEvent>
#include <QMatrix4x4>
#include <QVector3D>
#include <QSurfaceFormat>
#include <QDebug>
#include <QPainter>
#include <QFont>
#include <QOpenGLContext>
#include <cstddef>
#include <QtMath>
#include <algorithm>
#include <cmath>


namespace {
constexpr float ROOM_W = 12.0f;
constexpr float ROOM_D = 9.0f;
constexpr float PI = 3.14159265358979323846f;

struct MeshBuilder {
    std::vector<Scene3DWidget::Vertex> data;

    void vertex(const QVector3D& p, const QVector3D& n, const QVector3D& c) {
        data.push_back({p.x(),p.y(),p.z(), n.x(),n.y(),n.z(), c.x(),c.y(),c.z()});
    }
    void tri(const QVector3D& a, const QVector3D& b, const QVector3D& c,
             const QVector3D& n, const QVector3D& color) {
        vertex(a,n,color); vertex(b,n,color); vertex(c,n,color);
    }
    void quad(const QVector3D& a, const QVector3D& b, const QVector3D& c, const QVector3D& d,
              const QVector3D& normal, const QVector3D& color) {
        tri(a,b,c,normal,color); tri(a,c,d,normal,color);
    }
    void box(float x,float y,float z,float w,float d,float h,const QVector3D& color) {
        const QVector3D p000(x,y,z), p100(x+w,y,z), p110(x+w,y+d,z), p010(x,y+d,z);
        const QVector3D p001(x,y,z+h), p101(x+w,y,z+h), p111(x+w,y+d,z+h), p011(x,y+d,z+h);
        quad(p000,p010,p110,p100,{0,0,-1},color*0.66f);
        quad(p001,p101,p111,p011,{0,0,1},color*1.08f);
        quad(p000,p100,p101,p001,{0,-1,0},color*0.78f);
        quad(p010,p011,p111,p110,{0,1,0},color*0.92f);
        quad(p000,p001,p011,p010,{-1,0,0},color*0.86f);
        quad(p100,p110,p111,p101,{1,0,0},color*0.72f);
    }
    void cylinder(float x,float y,float z,float radius,float height,const QVector3D& color,int slices=28) {
        const QVector3D topCenter(x,y,z+height), bottomCenter(x,y,z);
        for(int i=0;i<slices;++i) {
            const float a0=2.0f*PI*float(i)/float(slices), a1=2.0f*PI*float(i+1)/float(slices);
            const QVector3D b0(x+radius*std::cos(a0),y+radius*std::sin(a0),z);
            const QVector3D b1(x+radius*std::cos(a1),y+radius*std::sin(a1),z);
            const QVector3D t0(b0.x(),b0.y(),z+height), t1(b1.x(),b1.y(),z+height);
            QVector3D n0(std::cos(a0),std::sin(a0),0), n1(std::cos(a1),std::sin(a1),0);
            tri(b0,b1,t1,n0,color*0.83f); tri(b0,t1,t0,n1,color*0.93f);
            tri(bottomCenter,b1,b0,{0,0,-1},color*0.58f);
            tri(topCenter,t0,t1,{0,0,1},color*1.12f);
        }
    }
    void sphere(float cx,float cy,float cz,float radius,const QVector3D& color,int rings=10,int slices=16) {
        for(int r=0;r<rings;++r) {
            const float p0=-PI/2.0f+PI*float(r)/float(rings);
            const float p1=-PI/2.0f+PI*float(r+1)/float(rings);
            for(int s=0;s<slices;++s) {
                const float t0=2.0f*PI*float(s)/float(slices);
                const float t1=2.0f*PI*float(s+1)/float(slices);
                auto point=[&](float p,float t){return QVector3D(cx+radius*std::cos(p)*std::cos(t),cy+radius*std::cos(p)*std::sin(t),cz+radius*std::sin(p));};
                QVector3D a=point(p0,t0), b=point(p0,t1), c=point(p1,t1), d=point(p1,t0);
                QVector3D na=(a-QVector3D(cx,cy,cz)).normalized(), nb=(b-QVector3D(cx,cy,cz)).normalized();
                QVector3D nc=(c-QVector3D(cx,cy,cz)).normalized(), nd=(d-QVector3D(cx,cy,cz)).normalized();
                tri(a,b,c,na,color); tri(a,c,d,nd,color);
            }
        }
    }
};

QVector3D rgb(int r,int g,int b) { return QVector3D(r/255.0f,g/255.0f,b/255.0f); }
}

Scene3DWidget::Scene3DWidget(QWidget* parent) : QOpenGLWidget(parent) {
    setMinimumSize(720, 500);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setUpdateBehavior(QOpenGLWidget::NoPartialUpdate);
    setFormat(QSurfaceFormat::defaultFormat());
    dirtPatches_ = {{1.5,1.1,68,68},{3.8,1.2,42,42},{6.0,1.2,76,76},{8.7,1.4,31,31}};
    // Load the six detailed offline room meshes. A procedural fallback remains
    // available if an asset is missing or fails validation.
    MeshAssetLoader loader;
    for (int i = 0; i < static_cast<int>(roomGeometry_.size()); ++i) {
        QString error;
        if (!loader.loadRoomMesh(i, roomGeometry_[static_cast<std::size_t>(i)], &error))
            qWarning() << "NOVA 3D asset warning:" << error;
    }
}

Scene3DWidget::~Scene3DWidget() {
    // Release GL-owned resources while this widget's context is still current.
    if (context() && context()->isValid()) {
        makeCurrent();
        shader_.removeAllShaders();
        vbo_.destroy();
        vao_.destroy();
        doneCurrent();
    }
}

void Scene3DWidget::setRoomIndex(int index) { roomIndex_ = std::clamp(index,0,5); update(); }
void Scene3DWidget::setDirtPatches(const std::vector<DirtPatch>& patches) { dirtPatches_ = patches; update(); }
void Scene3DWidget::setRobotPosition(double x,double y) { robotX_=x; robotY_=y; update(); }
void Scene3DWidget::resetCamera() { yaw_=-56.0f; pitch_=33.0f; distance_=16.5f; update(); }

void Scene3DWidget::initializeGL() {
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glEnable(GL_MULTISAMPLE);

    const char* vertexShader = R"(
        #version 330 core
        layout(location=0) in vec3 aPosition;
        layout(location=1) in vec3 aNormal;
        layout(location=2) in vec3 aColor;
        uniform mat4 uMvp;
        uniform mat4 uModel;
        uniform mat3 uNormalMatrix;
        out vec3 vNormal;
        out vec3 vColor;
        out vec3 vWorld;
        void main() {
            vec4 world = uModel * vec4(aPosition, 1.0);
            vWorld = world.xyz;
            vNormal = normalize(uNormalMatrix * aNormal);
            vColor = aColor;
            gl_Position = uMvp * vec4(aPosition, 1.0);
        }
    )";
    const char* fragmentShader = R"(
        #version 330 core
        in vec3 vNormal;
        in vec3 vColor;
        in vec3 vWorld;
        uniform vec3 uCamera;
        out vec4 fragColor;
        void main() {
            vec3 N = normalize(vNormal);
            vec3 L = normalize(vec3(-0.45, -0.35, 0.82));
            vec3 V = normalize(uCamera - vWorld);
            vec3 H = normalize(L + V);
            float diffuse = max(dot(N,L), 0.0);
            float specular = pow(max(dot(N,H),0.0), 30.0) * 0.22;
            float ambient = 0.43;
            vec3 color = vColor * (ambient + 0.72 * diffuse) + vec3(specular);
            float fog = clamp(length(uCamera-vWorld)/44.0, 0.0, 0.32);
            color = mix(color, vec3(0.035,0.055,0.073), fog);
            fragColor = vec4(color,1.0);
        }
    )";

    const bool vertexReady = shader_.addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShader);
    const bool fragmentReady = shader_.addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShader);
    if (!vertexReady || !fragmentReady || !shader_.link()) {
        qWarning() << "NOVA OpenGL shader setup failed:" << shader_.log();
        initialized_ = false;
        return;
    }
    const bool vaoReady = vao_.create();
    const bool vboReady = vbo_.create();
    initialized_ = vaoReady && vboReady;
    if (!initialized_) qWarning() << "NOVA could not create OpenGL vertex resources.";
}

void Scene3DWidget::resizeGL(int width,int height) { glViewport(0,0,width,height); }

void Scene3DWidget::buildRoom(std::vector<Vertex>& out) const {
    MeshBuilder m;
    const QVector3D oakA=rgb(142,94,58), oakB=rgb(164,116,76), wall=rgb(222,214,195);
    const QVector3D trim=rgb(105,83,61), dark=rgb(45,50,48), glass=rgb(75,139,163);

    // Structural shell: an open-front architectural cutaway with perspective depth.
    m.box(0,0,-0.16f,ROOM_W,ROOM_D,0.16f,rgb(48,45,39));
    for(int i=0;i<18;++i) {
        const float y=i*0.50f;
        m.box(0.03f,y,0.006f,11.94f,0.46f,0.018f,(i%2)?oakA:oakB);
        m.box(0.03f,y+0.47f,0.006f,11.94f,0.025f,0.019f,rgb(73,58,45));
    }
    // Back and left walls, baseboards and vertical trim.
    m.box(0.0f,8.82f,0.0f,ROOM_W,0.18f,3.25f,wall);
    m.box(0.0f,0.0f,0.0f,0.18f,ROOM_D,3.25f,wall);
    m.box(0.18f,8.68f,0.0f,11.82f,0.14f,0.18f,trim);
    m.box(0.18f,0.18f,0.0f,0.14f,8.5f,0.18f,trim);
    for(int x=0;x<=12;x+=3) m.box(float(x),8.68f,0.18f,0.045f,0.10f,3.0f,rgb(199,188,166));
    // Large window in rear wall with mullions and ledge.
    m.box(3.05f,8.60f,1.05f,4.15f,0.06f,1.55f,dark);
    m.box(3.12f,8.56f,1.12f,4.01f,0.025f,1.41f,glass);
    m.box(5.08f,8.53f,1.10f,0.07f,0.05f,1.45f,rgb(225,223,210));
    m.box(3.08f,8.52f,1.77f,4.08f,0.05f,0.06f,rgb(225,223,210));
    m.box(2.92f,8.42f,0.96f,4.42f,0.26f,0.12f,rgb(205,193,172));
    // Simple framed wall art on the left wall.
    m.box(0.20f,3.8f,1.35f,0.05f,1.55f,1.05f,trim);
    m.box(0.26f,3.9f,1.44f,0.025f,1.35f,0.87f,rgb(73,112,118));
    m.box(0.20f,5.75f,2.45f,0.05f,0.75f,0.48f,trim);
    m.box(0.26f,5.80f,2.50f,0.025f,0.65f,0.38f,rgb(185,139,90));

    // Room-specific finishes and furniture.
    switch(roomIndex_) {
    case 0: // Living room
        m.box(1.45f,2.25f,0.035f,6.15f,4.15f,0.055f,rgb(66,75,75)); // rug
        m.box(1.65f,6.55f,0.05f,4.0f,0.68f,0.52f,rgb(75,105,112)); // sofa base
        m.box(1.65f,7.08f,0.50f,4.0f,0.20f,0.92f,rgb(64,91,99)); // sofa back
        m.box(1.65f,6.46f,0.05f,0.34f,0.92f,0.83f,rgb(59,82,89));
        m.box(5.31f,6.46f,0.05f,0.34f,0.92f,0.83f,rgb(59,82,89));
        for(int i=0;i<3;++i) m.box(2.05f+i*1.12f,6.63f,0.58f,1.02f,0.48f,0.18f,rgb(121+i*4,145+i*3,145+i*2));
        m.box(6.40f,3.30f,0.10f,2.30f,1.15f,0.22f,rgb(111,77,51));
        m.box(6.30f,3.20f,0.32f,2.50f,1.35f,0.13f,rgb(156,111,70));
        for(int x=0;x<2;++x) for(int y=0;y<2;++y) m.cylinder(6.58f+x*1.95f,3.43f+y*0.82f,0.03f,0.045f,0.30f,dark,12);
        m.box(0.65f,4.2f,0.08f,0.48f,2.1f,0.55f,rgb(98,75,53));
        m.box(0.72f,4.35f,0.65f,0.12f,1.8f,1.08f,rgb(22,30,34)); // TV screen
        m.cylinder(10.2f,2.0f,0.04f,0.20f,0.32f,rgb(95,69,50));
        for(int j=0;j<5;++j) m.sphere(10.2f+0.25f*std::cos(j*1.2f),2.0f+0.25f*std::sin(j*1.2f),0.68f,0.20f,rgb(65,111+j*8,72));
        break;
    case 1: // Kitchen
        for(int i=0;i<5;++i) m.box(0.6f+i*1.12f,7.15f,0.12f,1.05f,1.05f,0.82f,rgb(119,126,115));
        m.box(0.55f,7.02f,0.96f,5.65f,1.30f,0.12f,rgb(226,221,204));
        m.box(0.72f,7.04f,1.10f,1.42f,0.05f,0.03f,rgb(70,76,72)); // sink
        m.box(7.4f,6.95f,0.10f,3.55f,1.20f,1.0f,rgb(129,105,79));
        m.box(7.30f,6.86f,1.12f,3.75f,1.40f,0.13f,rgb(222,213,191));
        m.box(7.62f,2.70f,0.08f,2.85f,1.45f,0.90f,rgb(115,127,124));
        m.box(7.48f,2.60f,1.00f,3.12f,1.65f,0.12f,rgb(228,222,205));
        m.box(8.1f,3.05f,1.14f,0.85f,0.08f,0.025f,rgb(72,80,78));
        m.box(9.35f,3.05f,1.14f,0.85f,0.08f,0.025f,rgb(72,80,78));
        m.box(0.55f,1.1f,0.08f,1.35f,1.3f,2.12f,rgb(174,178,174));
        m.box(0.72f,1.04f,0.15f,1.02f,0.08f,0.85f,rgb(68,78,81));
        break;
    case 2: // Bedroom
        m.box(3.1f,5.0f,0.08f,4.0f,2.7f,0.32f,rgb(103,76,58));
        m.box(3.18f,5.08f,0.40f,3.84f,2.53f,0.30f,rgb(220,218,202));
        m.box(3.30f,5.10f,0.72f,3.58f,1.36f,0.13f,rgb(84,124,139));
        m.box(3.52f,7.04f,0.42f,1.42f,0.42f,0.24f,rgb(235,231,216));
        m.box(5.30f,7.04f,0.42f,1.42f,0.42f,0.24f,rgb(235,231,216));
        m.box(0.65f,5.4f,0.10f,1.55f,1.35f,2.25f,rgb(112,83,60));
        m.box(0.68f,5.45f,2.38f,1.49f,1.25f,0.08f,rgb(146,111,79));
        for(int i=0;i<2;++i) {
            m.box(7.65f+i*1.2f,6.95f,0.08f,0.82f,0.70f,0.55f,rgb(123,91,65));
            m.cylinder(8.06f+i*1.2f,7.30f,0.64f,0.20f,0.26f,rgb(222,185,116));
            m.sphere(8.06f+i*1.2f,7.30f,0.96f,0.26f,rgb(242,222,173));
        }
        break;
    case 3: // Bathroom
        // Porcelain-style floor tiles and blue-white fixtures.
        for(int x=0;x<12;++x) for(int y=0;y<9;++y)
            m.box(x+0.02f,y+0.02f,0.012f,0.94f,0.94f,0.012f,((x+y)%2)?rgb(202,213,211):rgb(222,228,222));
        m.box(0.75f,6.5f,0.12f,3.65f,1.45f,0.58f,rgb(225,229,223));
        m.box(0.95f,6.67f,0.72f,3.28f,1.12f,0.12f,rgb(243,245,236));
        m.box(5.15f,6.65f,0.10f,1.95f,1.30f,0.72f,rgb(206,213,210));
        m.cylinder(6.12f,7.28f,0.85f,0.43f,0.10f,rgb(236,239,229));
        m.cylinder(9.1f,5.8f,0.06f,0.62f,0.42f,rgb(227,233,230));
        m.sphere(9.1f,5.8f,0.45f,0.55f,rgb(240,243,235));
        m.cylinder(9.1f,5.8f,0.46f,0.35f,0.04f,rgb(211,223,220));
        m.box(0.55f,1.25f,0.10f,1.2f,0.7f,0.85f,rgb(214,221,215));
        m.cylinder(1.15f,1.58f,0.97f,0.32f,0.07f,rgb(243,244,237));
        break;
    case 4: // Dining room
        m.box(3.30f,3.55f,0.76f,5.0f,2.25f,0.18f,rgb(139,94,58));
        for(int x=0;x<2;++x) for(int y=0;y<2;++y)
            m.box(3.65f+x*4.10f,3.85f+y*1.55f,0.08f,0.22f,0.22f,0.70f,rgb(83,60,43));
        for(int i=0;i<3;++i) {
            m.box(3.65f+i*1.9f,2.45f,0.08f,1.05f,0.76f,0.56f,rgb(114,79,55));
            m.box(3.65f+i*1.9f,3.08f,0.58f,1.05f,0.14f,0.72f,rgb(125,89,62));
            m.box(3.65f+i*1.9f,6.1f,0.08f,1.05f,0.76f,0.56f,rgb(114,79,55));
            m.box(3.65f+i*1.9f,6.68f,0.58f,1.05f,0.14f,0.72f,rgb(125,89,62));
        }
        m.box(0.65f,6.65f,0.1f,1.5f,1.20f,0.82f,rgb(103,81,61));
        m.box(0.55f,6.55f,0.95f,1.7f,1.40f,0.12f,rgb(163,126,84));
        break;
    case 5: // Home office
        m.box(2.5f,6.3f,0.78f,5.4f,1.0f,0.16f,rgb(120,86,59));
        for(int i=0;i<3;++i) m.box(2.8f+i*2.4f,6.45f,0.08f,0.13f,0.13f,0.70f,rgb(78,59,43));
        m.box(4.0f,6.44f,0.97f,2.0f,0.10f,1.20f,rgb(30,39,44));
        m.box(4.08f,6.38f,1.05f,1.84f,0.03f,1.04f,rgb(74,129,142));
        m.box(2.75f,4.25f,0.08f,1.5f,1.0f,0.53f,rgb(92,104,98));
        m.box(2.75f,4.25f,0.58f,1.5f,0.18f,0.74f,rgb(72,83,79));
        m.box(9.3f,6.8f,0.1f,1.45f,1.28f,2.1f,rgb(103,75,55));
        for(int i=0;i<5;++i) m.box(9.36f,6.84f,0.45f+i*0.35f,1.30f,1.12f,0.035f,rgb(180-i*10,124+i*5,75+i*7));
        m.cylinder(8.4f,2.1f,0.04f,0.32f,0.40f,rgb(101,73,49));
        for(int i=0;i<7;++i) m.sphere(8.4f+0.4f*std::cos(i*0.9f),2.1f+0.4f*std::sin(i*0.9f),0.95f+(i%3)*0.1f,0.34f,rgb(52,110,73));
        break;
    }

    out.insert(out.end(),m.data.begin(),m.data.end());
}

void Scene3DWidget::buildDirt(std::vector<Vertex>& out) const {
    MeshBuilder m;
    for(const auto& patch:dirtPatches_) {
        if(patch.level<=0) continue;
        const float f=std::clamp(float(patch.level)/100.0f,0.0f,1.0f);
        const float radius=0.055f+0.09f*f;
        const QVector3D color=QVector3D(0.26f+0.52f*f,0.15f+0.20f*f,0.07f+0.05f*f);
        m.cylinder(float(patch.x),float(patch.y),0.035f,radius,0.018f+0.012f*f,color,20);
        m.sphere(float(patch.x)+radius*0.35f,float(patch.y)-radius*0.18f,0.045f,radius*0.45f,color*0.82f,6,10);
    }
    out.insert(out.end(),m.data.begin(),m.data.end());
}

void Scene3DWidget::buildRobot(std::vector<Vertex>& out) const {
    MeshBuilder m;
    const float x=float(robotX_), y=float(robotY_);
    // A compact autonomous vacuum: rubber bumper, alloy shell, sensor crown and twin drive wheels.
    m.cylinder(x,y,0.055f,0.52f,0.15f,rgb(35,42,46),40);
    m.cylinder(x,y,0.13f,0.47f,0.28f,rgb(48,69,78),40);
    m.cylinder(x,y,0.405f,0.405f,0.055f,rgb(189,202,198),40);
    m.cylinder(x,y,0.46f,0.31f,0.045f,rgb(54,83,89),40);
    m.cylinder(x+0.05f,y+0.025f,0.505f,0.12f,0.13f,rgb(28,36,41),24);
    m.cylinder(x+0.05f,y+0.025f,0.63f,0.105f,0.025f,rgb(46,202,187),24);
    m.box(x-0.12f,y-0.485f,0.16f,0.24f,0.035f,0.12f,rgb(31,35,38));
    m.box(x-0.45f,y-0.12f,0.13f,0.08f,0.24f,0.15f,rgb(24,30,33));
    m.box(x+0.37f,y-0.12f,0.13f,0.08f,0.24f,0.15f,rgb(24,30,33));
    m.sphere(x,y-0.46f,0.27f,0.075f,rgb(55,222,203),8,14);
    out.insert(out.end(),m.data.begin(),m.data.end());
}

void Scene3DWidget::paintGL() {
    glClearColor(0.035f,0.055f,0.073f,1.0f);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    if(!initialized_) {
        QPainter painter(this);
        painter.setPen(QColor("#A9C0C9"));
        painter.setFont(QFont("Segoe UI", 12, QFont::DemiBold));
        painter.drawText(rect(), Qt::AlignCenter,
                         "NOVA 3D VIEW\nOpenGL 3.3 is unavailable.\nUpdate the graphics driver or check the Qt OpenGL components.");
        return;
    }

    std::vector<Vertex> vertices;
    vertices.reserve(180000);
    const auto& roomMesh = roomGeometry_[static_cast<std::size_t>(roomIndex_)];
    if (roomMesh.empty()) buildRoom(vertices);
    else vertices.insert(vertices.end(), roomMesh.begin(), roomMesh.end());
    buildDirt(vertices);
    buildRobot(vertices);
    if(vertices.empty()) return;

    const QVector3D target(6.0f,4.55f,0.8f);
    const float yaw=qDegreesToRadians(yaw_);
    const float pitch=qDegreesToRadians(pitch_);
    const QVector3D camera = target + QVector3D(distance_*std::cos(pitch)*std::cos(yaw),
                                                 distance_*std::cos(pitch)*std::sin(yaw),
                                                 distance_*std::sin(pitch));
    QMatrix4x4 projection;
    projection.perspective(42.0f,float(width())/std::max(1,height()),0.1f,100.0f);
    QMatrix4x4 view;
    view.lookAt(camera,target,QVector3D(0,0,1));
    QMatrix4x4 model;
    const QMatrix4x4 mvp=projection*view*model;

    shader_.bind();
    shader_.setUniformValue("uMvp",mvp);
    shader_.setUniformValue("uModel",model);
    shader_.setUniformValue("uNormalMatrix",model.normalMatrix());
    shader_.setUniformValue("uCamera",camera);
    vao_.bind();
    vbo_.bind();
    vbo_.allocate(vertices.data(),int(vertices.size()*sizeof(Vertex)));
    shader_.enableAttributeArray(0);
    shader_.enableAttributeArray(1);
    shader_.enableAttributeArray(2);
    shader_.setAttributeBuffer(0,GL_FLOAT,offsetof(Vertex,px),3,sizeof(Vertex));
    shader_.setAttributeBuffer(1,GL_FLOAT,offsetof(Vertex,nx),3,sizeof(Vertex));
    shader_.setAttributeBuffer(2,GL_FLOAT,offsetof(Vertex,r),3,sizeof(Vertex));
    glDrawArrays(GL_TRIANGLES,0,int(vertices.size()));
    vao_.release();
    shader_.release();
}

void Scene3DWidget::mousePressEvent(QMouseEvent* event) {
    if(event->button()==Qt::LeftButton) { dragging_=true; lastMouse_=event->position().toPoint(); }
}
void Scene3DWidget::mouseMoveEvent(QMouseEvent* event) {
    if(!dragging_) return;
    const QPoint current=event->position().toPoint();
    const QPoint delta=current-lastMouse_;
    yaw_ += delta.x()*0.45f;
    pitch_ = std::clamp(pitch_+delta.y()*0.35f,12.0f,72.0f);
    lastMouse_=current;
    update();
}
void Scene3DWidget::mouseReleaseEvent(QMouseEvent* event) {
    if(event->button()==Qt::LeftButton) dragging_=false;
}
void Scene3DWidget::wheelEvent(QWheelEvent* event) {
    distance_=std::clamp(distance_-event->angleDelta().y()/120.0f*0.85f,12.0f,30.0f);
    update();
}
