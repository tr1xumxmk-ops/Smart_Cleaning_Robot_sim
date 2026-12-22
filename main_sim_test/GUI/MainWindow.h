#pragma once

#include <QMainWindow>
#include <QTimer>
#include "../Core/CleaningSystem.h"

class Scene3DWidget;
class QLabel;
class QComboBox;
class QProgressBar;
class QPushButton;

class MainWindow final : public QMainWindow {
public:
    explicit MainWindow(int initialRoom = 0, QWidget* parent = nullptr);

private:
    void buildInterface();
    void updateScene();
    void refreshUi();
    void onTick();

    CleaningSystem system_;
    QTimer timer_;
    Scene3DWidget* scene_ = nullptr;
    QComboBox* roomBox_ = nullptr;
    QLabel *statusValue_ = nullptr, *batteryValue_ = nullptr, *progressValue_ = nullptr;
    QLabel *stepsValue_ = nullptr, *dirtValue_ = nullptr, *targetValue_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QPushButton *startButton_ = nullptr, *pauseButton_ = nullptr;
};
