#include "GUI/MainMenuWindow.h"

#include <QApplication>
#include <QFont>
#include <QSurfaceFormat>
#include <QIcon>
#include <QCoreApplication>

int main(int argc, char* argv[]) {
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setDepthBufferSize(24);
    format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);

    QApplication app(argc, argv);
    app.setApplicationName("NOVA — Smart Cleaning Robot");
    app.setOrganizationName("NOVA A-G02");
    app.setWindowIcon(QIcon(QCoreApplication::applicationDirPath()+"/assets/nova_mark.png"));
    app.setFont(QFont("Segoe UI", 10));

    MainMenuWindow menu;
    menu.show();
    return app.exec();
}
