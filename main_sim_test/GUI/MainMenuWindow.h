#pragma once

#include <QMainWindow>

class MainWindow;
class Scene3DWidget;
class QLabel;

class MainMenuWindow final : public QMainWindow {
public:
    explicit MainMenuWindow(QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void launchMission();
    void showEnvironments();
    void showFieldGuide();
    void showTeam();
    void showSettings();

    int selectedRoom_ = 0;
    MainWindow* mission_ = nullptr;
    Scene3DWidget* previewScene_ = nullptr;
};
