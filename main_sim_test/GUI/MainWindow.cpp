#include "MainWindow.h"
#include "Scene3DWidget.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>
#include <QCoreApplication>
#include <QPixmap>
#include <QFileInfo>
#include <algorithm>

namespace {
QLabel* label(const QString& text,int size=10,const QString& color="#D9E4E8",bool bold=false) {
    auto* l=new QLabel(text);
    l->setStyleSheet(QString("color:%1;background:transparent;font-size:%2px;font-weight:%3;").arg(color).arg(size).arg(bold?"800":"500"));
    return l;
}
QFrame* panel() {
    auto* f=new QFrame;
    f->setStyleSheet("QFrame{background:#121E2A;border:1px solid #263D4D;border-radius:16px;}");
    return f;
}
QPushButton* action(const QString& text,bool primary=false) {
    auto* b=new QPushButton(text);
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(45);
    b->setStyleSheet(primary
      ? "QPushButton{background:#70D7C8;color:#081820;border:0;border-radius:9px;padding:10px 15px;font-size:11px;font-weight:900;letter-spacing:1px;} QPushButton:hover{background:#9BEADD;} QPushButton:pressed{background:#46B8AA;}"
      : "QPushButton{background:#1B2C3A;color:#DDE9EC;border:1px solid #365364;border-radius:9px;padding:9px 14px;font-size:10px;font-weight:800;} QPushButton:hover{background:#273E4E;border-color:#65C8BE;}");
    return b;
}
QProgressBar* progressBar() {
    auto* p=new QProgressBar; p->setRange(0,100); p->setTextVisible(false); p->setFixedHeight(10);
    p->setStyleSheet("QProgressBar{background:#263746;border:0;border-radius:5px;} QProgressBar::chunk{background:#62D0BF;border-radius:5px;}");
    return p;
}
}

MainWindow::MainWindow(int initialRoom,QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("NOVA | Mission Control");
    resize(1440,900);
    setMinimumSize(1120,760);
    setAttribute(Qt::WA_DeleteOnClose);
    setStyleSheet("QMainWindow{background:#09131D;} QLabel{font-family:'Segoe UI';} QComboBox{background:#1A2C3A;color:#ECF5F6;border:1px solid #355365;border-radius:8px;padding:9px 12px;font-size:11px;} QComboBox QAbstractItemView{background:#142330;color:white;selection-background-color:#2B766F;}");
    buildInterface();
    system_.selectRoom(initialRoom);
    roomBox_->setCurrentIndex(std::clamp(initialRoom,0,5));
    updateScene(); refreshUi();
    connect(&timer_,&QTimer::timeout,this,&MainWindow::onTick);
}

void MainWindow::buildInterface() {
    auto* central=new QWidget; setCentralWidget(central);
    auto* root=new QVBoxLayout(central); root->setContentsMargins(22,17,22,18); root->setSpacing(14);

    // Premium command header.
    auto* header=new QHBoxLayout;
    auto* mark=label("N",22,"#071820",true); mark->setAlignment(Qt::AlignCenter); mark->setFixedSize(48,48);
    mark->setStyleSheet("background:#72D5C5;color:#08202A;border-radius:13px;font-size:25px;font-weight:1000;");
    auto* brand=new QVBoxLayout; brand->setSpacing(1);
    brand->addWidget(label("NOVA  /  SMART CLEANING ROBOT",15,"#F0F6F8",true));
    brand->addWidget(label("AUTONOMOUS HOME CARE  •  MISSION CONTROL",8,"#7895A5",true));
    header->addWidget(mark); header->addLayout(brand); header->addStretch();
    auto* live=label("●  SIMULATION ONLINE",9,"#82E0CC",true);
    live->setStyleSheet("background:#122E31;color:#82E0CC;border:1px solid #285C5B;border-radius:10px;padding:9px 12px;font-weight:800;");
    header->addWidget(live);
    auto* back=action("←  MAIN MENU"); connect(back,&QPushButton::clicked,this,&QWidget::close); header->addWidget(back);
    root->addLayout(header);

    auto* body=new QHBoxLayout; body->setSpacing(14);
    auto* scenePanel=panel(); auto* sceneLayout=new QVBoxLayout(scenePanel); sceneLayout->setContentsMargins(15,14,15,14); sceneLayout->setSpacing(9);
    auto* sceneHeader=new QHBoxLayout; sceneHeader->addWidget(label("LIVE ENVIRONMENT",10,"#E7F2F4",true)); sceneHeader->addStretch(); sceneHeader->addWidget(label("REAL-TIME 3D  •  DRAG TO ORBIT  •  WHEEL TO ZOOM",8,"#77BFC0",true));
    sceneLayout->addLayout(sceneHeader);
    scene_=new Scene3DWidget; scene_->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    scene_->setStyleSheet("border:1px solid #304C5A;border-radius:11px;background:#0A141D;");
    sceneLayout->addWidget(scene_,1);
    auto* sceneFooter=new QHBoxLayout; sceneFooter->addWidget(label("●  NOVA R1 ROBOT",8,"#70D8C7",true)); sceneFooter->addStretch(); sceneFooter->addWidget(label("PERSPECTIVE VIEW / OPENGL 3.3",8,"#77909E")); sceneLayout->addLayout(sceneFooter);
    body->addWidget(scenePanel,1);

    auto* side=panel(); side->setFixedWidth(322); auto* controls=new QVBoxLayout(side); controls->setContentsMargins(18,17,18,17); controls->setSpacing(10);
    controls->addWidget(label("MISSION CONSOLE",12,"#F0F5F4",true));
    controls->addWidget(label("SELECT ENVIRONMENT",8,"#7996A7",true));
    roomBox_=new QComboBox; roomBox_->addItems({"Living Room","Kitchen","Bedroom","Bathroom","Dining Room","Home Office"});
    controls->addWidget(roomBox_);
    connect(roomBox_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int i){
        timer_.stop();
        system_.selectRoom(i);
        updateScene();
        refreshUi();
    });

    auto* statusCard=panel(); auto* statusLayout=new QVBoxLayout(statusCard); statusLayout->setContentsMargins(12,10,12,10); statusLayout->setSpacing(3);
    statusLayout->addWidget(label("ROBOT STATUS",8,"#7E9BAB",true)); statusValue_=label("STANDBY",15,"#7DE0CB",true); statusLayout->addWidget(statusValue_); controls->addWidget(statusCard);

    controls->addSpacing(2); controls->addWidget(label("CLEANING COMPLETION",8,"#7895A6",true));
    auto* progressRow=new QHBoxLayout; progressValue_=label("0%",24,"#ECF5F5",true); progressRow->addWidget(progressValue_); progressRow->addStretch(); progressRow->addWidget(label("CURRENT ROOM",8,"#7996A7",true)); controls->addLayout(progressRow);
    progressBar_=progressBar(); controls->addWidget(progressBar_);

    auto* statGrid=new QGridLayout; statGrid->setHorizontalSpacing(8); statGrid->setVerticalSpacing(8);
    auto statBox=[&](const QString& caption,QLabel*& value){auto* f=panel();auto* l=new QVBoxLayout(f);l->setContentsMargins(10,8,10,8);l->setSpacing(2);l->addWidget(label(caption,7,"#7B98A8",true));value=label("—",14,"#E7F1F1",true);l->addWidget(value);return f;};
    statGrid->addWidget(statBox("BATTERY",batteryValue_),0,0);
    statGrid->addWidget(statBox("CLEANING STEPS",stepsValue_),0,1);
    statGrid->addWidget(statBox("DIRT REMAINING",dirtValue_),1,0);
    statGrid->addWidget(statBox("TARGET PATCH",targetValue_),1,1);
    controls->addLayout(statGrid);

    controls->addSpacing(6);
    startButton_=action("▶  DEPLOY CLEANING",true);
    connect(startButton_,&QPushButton::clicked,this,[this]{
        system_.start();
        const auto s=system_.state();
        if(s==CleaningSystem::State::Moving || s==CleaningSystem::State::Cleaning) timer_.start(33);
        else timer_.stop();
        updateScene(); refreshUi();
    });
    controls->addWidget(startButton_);
    pauseButton_=action("Ⅱ  PAUSE / RESUME");
    connect(pauseButton_,&QPushButton::clicked,this,[this]{
        system_.pauseResume();
        const auto s=system_.state();
        if(s==CleaningSystem::State::Moving || s==CleaningSystem::State::Cleaning) timer_.start(33);
        else timer_.stop();
        refreshUi();
    });
    controls->addWidget(pauseButton_);
    auto* utility=new QHBoxLayout;
    auto* recharge=action("↯  RECHARGE"); connect(recharge,&QPushButton::clicked,this,[this]{timer_.stop();system_.recharge();refreshUi();}); utility->addWidget(recharge);
    auto* reset=action("↻  RESET"); connect(reset,&QPushButton::clicked,this,[this]{timer_.stop();system_.resetCurrentRoom();updateScene();refreshUi();}); utility->addWidget(reset);
    controls->addLayout(utility);
    controls->addStretch();
    controls->addWidget(label("DECISION ENGINE",8,"#7B98A8",true));
    auto* engine=label("Highest Dirt First\nGreedy selection • Smooth navigation\nIncremental cleaning • Battery model",8,"#B4C6C9");
    engine->setStyleSheet("background:#0D1B25;border:1px solid #294453;border-radius:10px;padding:11px;color:#B4C6C9;"); controls->addWidget(engine);
    body->addWidget(side);
    root->addLayout(body,1);

    auto* footer=new QHBoxLayout;
    footer->addWidget(label("NOVA R1  /  C++17 + QT 6 + OPENGL",8,"#668293",true)); footer->addStretch();
    footer->addWidget(label("GROUP A-G02  •  SECOND STAGE / EVENING A",8,"#668293",true));
    root->addLayout(footer);
}

void MainWindow::updateScene() {
    scene_->setRoomIndex(system_.currentRoomIndex());
    scene_->setDirtPatches(system_.currentRoom().patches());
    scene_->setRobotPosition(system_.robot().x(),system_.robot().y());
}

void MainWindow::refreshUi() {
    statusValue_->setText(QString::fromLatin1(system_.stateText()));
    progressValue_->setText(QString::number(system_.cleanedPercent())+"%");
    progressBar_->setValue(system_.cleanedPercent());
    batteryValue_->setText(QString::number(int(std::round(system_.battery())))+"%");
    stepsValue_->setText(QString::number(system_.cleaningSteps()));
    dirtValue_->setText(QString::number(system_.remainingDirt()));
    targetValue_->setText(system_.targetPatchIndex()<0?"—":QString("P-%1").arg(system_.targetPatchIndex()+1));
    const auto state=system_.state();
    const bool moving=(state==CleaningSystem::State::Moving || state==CleaningSystem::State::Cleaning);
    pauseButton_->setEnabled(moving || state==CleaningSystem::State::Paused);
    startButton_->setText(state==CleaningSystem::State::Paused?"▶  RESUME MISSION":"▶  DEPLOY CLEANING");
}

void MainWindow::onTick() {
    const auto before = system_.state();
    if(before!=CleaningSystem::State::Moving && before!=CleaningSystem::State::Cleaning) {
        timer_.stop();
        return;
    }
    system_.tick(0.033);
    updateScene();
    refreshUi();
    const auto after = system_.state();
    if(after!=CleaningSystem::State::Moving && after!=CleaningSystem::State::Cleaning)
        timer_.stop();
}
