#include "MainMenuWindow.h"
#include "MainWindow.h"
#include "Scene3DWidget.h"

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFileInfo>
#include <QCoreApplication>
#include <QPixmap>
#include <QMessageBox>

namespace {
QLabel* menuText(const QString& text,int size,const QString& color,bool bold=false) {
    auto* l=new QLabel(text);
    l->setStyleSheet(QString("color:%1;background:transparent;font-size:%2px;font-weight:%3;").arg(color).arg(size).arg(bold?"900":"500"));
    return l;
}
QPushButton* menuButton(const QString& text,bool primary=false) {
    auto* b=new QPushButton(text); b->setCursor(Qt::PointingHandCursor); b->setMinimumHeight(primary?54:43);
    b->setStyleSheet(primary
      ? "QPushButton{background:#6DDBCA;color:#06171F;border:0;border-radius:8px;padding:12px 18px;text-align:left;font-size:12px;font-weight:1000;letter-spacing:1px;} QPushButton:hover{background:#A1F0E2;} QPushButton:pressed{background:#44B9AA;}"
      : "QPushButton{background:rgba(19,34,47,210);color:#DDE8EA;border:1px solid #304D60;border-radius:8px;padding:10px 18px;text-align:left;font-size:10px;font-weight:800;letter-spacing:1px;} QPushButton:hover{background:#203B4D;border-color:#66C8BE;color:#FFFFFF;}");
    return b;
}
QFrame* glassPanel() {
    auto* f=new QFrame; f->setStyleSheet("QFrame{background:rgba(12,25,37,225);border:1px solid #2A4759;border-radius:18px;}"); return f;
}
}

MainMenuWindow::MainMenuWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("NOVA | The Living Sanctuary");
    resize(1440,900); setMinimumSize(1120,720);
    setStyleSheet("QMainWindow{background:#07121D;} QLabel{font-family:'Segoe UI';}");
    auto* central=new QWidget; central->setAttribute(Qt::WA_TranslucentBackground); setCentralWidget(central);
    auto* root=new QHBoxLayout(central); root->setContentsMargins(42,34,42,34); root->setSpacing(24);

    // Left side — high-end game launcher presentation.
    auto* leftPanel=glassPanel(); leftPanel->setFixedWidth(420);
    auto* left=new QVBoxLayout(leftPanel); left->setContentsMargins(28,24,28,24); left->setSpacing(9);
    auto* institutional=new QHBoxLayout;
    auto* uniLogo=new QLabel; auto* engLogo=new QLabel;
    const QString assets=QCoreApplication::applicationDirPath()+"/assets/";
    QPixmap uni(assets+"university_logo.png"), eng(assets+"engineering_logo.png");
    uniLogo->setPixmap(uni.scaled(76,76,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    engLogo->setPixmap(eng.scaled(76,76,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    institutional->addWidget(uniLogo); institutional->addSpacing(8); institutional->addWidget(engLogo); institutional->addStretch();
    institutional->addWidget(menuText("A-G02",12,"#7EDBCD",true)); left->addLayout(institutional);

    left->addSpacing(16);
    left->addWidget(menuText("N O V A",46,"#F3F7F5",true));
    left->addWidget(menuText("THE LIVING SANCTUARY",11,"#79D6CB",true));
    auto* divider=new QFrame; divider->setFixedHeight(2); divider->setStyleSheet("background:#325A68;border:0;"); left->addSpacing(12); left->addWidget(divider);
    left->addSpacing(12);
    left->addWidget(menuText("A CLEANER WORLD.\nONE ROOM AT A TIME.",21,"#E7EEF0",true));
    auto* desc=menuText("Deploy NOVA R1 into a modern home, scan each environment, and restore every room with autonomous dirt-priority cleaning.",10,"#9BB1BB");
    desc->setWordWrap(true); desc->setStyleSheet("color:#9BB1BB;background:transparent;font-size:11px;line-height:1.6;"); left->addWidget(desc);
    left->addSpacing(20);

    auto* play=menuButton("▶   DEPLOY NOVA  /  START MISSION",true); connect(play,&QPushButton::clicked,this,&MainMenuWindow::launchMission); left->addWidget(play);
    auto* environments=menuButton("▦   SELECT ENVIRONMENT"); connect(environments,&QPushButton::clicked,this,&MainMenuWindow::showEnvironments); left->addWidget(environments);
    auto* guide=menuButton("◈   FIELD GUIDE  /  SYSTEM BRIEF"); connect(guide,&QPushButton::clicked,this,&MainMenuWindow::showFieldGuide); left->addWidget(guide);
    auto* team=menuButton("◎   TEAM & CREDITS"); connect(team,&QPushButton::clicked,this,&MainMenuWindow::showTeam); left->addWidget(team);
    auto* settings=menuButton("⚙   SETTINGS"); connect(settings,&QPushButton::clicked,this,&MainMenuWindow::showSettings); left->addWidget(settings);
    left->addStretch();
    left->addWidget(menuText("THE IRAQI UNIVERSITY  •  COLLEGE OF ENGINEERING",8,"#718D9C",true));
    left->addWidget(menuText("AI & ROBOTICS  /  SECOND STAGE  /  EVENING A",8,"#718D9C",true));

    // Right side — genuine perspective OpenGL room preview.
    auto* rightPanel=glassPanel(); auto* right=new QVBoxLayout(rightPanel); right->setContentsMargins(14,14,14,14); right->setSpacing(10);
    auto* topLine=new QHBoxLayout; topLine->addWidget(menuText("ENVIRONMENT PREVIEW",9,"#E8F2F3",true)); topLine->addStretch();
    auto* ready=menuText("●  ENGINE READY",8,"#72DBCB",true); ready->setStyleSheet("background:#113033;color:#72DBCB;border:1px solid #275A5B;border-radius:8px;padding:7px 10px;font-weight:900;"); topLine->addWidget(ready); right->addLayout(topLine);
    previewScene_=new Scene3DWidget; previewScene_->setRoomIndex(selectedRoom_); previewScene_->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    right->addWidget(previewScene_,1);
    auto* previewInfo=new QHBoxLayout;
    auto* room=menuText("LIVING ROOM  /  01",9,"#E5F0F1",true); room->setObjectName("previewRoomLabel"); previewInfo->addWidget(room);
    previewInfo->addStretch(); previewInfo->addWidget(menuText("OPENGL 3.3  •  REAL-TIME 3D",8,"#7897A5",true));
    right->addLayout(previewInfo);
    auto* lower=glassPanel(); auto* lowerLayout=new QGridLayout(lower); lowerLayout->setContentsMargins(15,11,15,11); lowerLayout->setHorizontalSpacing(22);
    lowerLayout->addWidget(menuText("06",19,"#72DACA",true),0,0); lowerLayout->addWidget(menuText("ROOM ENVIRONMENTS",7,"#829CA8",true),1,0);
    lowerLayout->addWidget(menuText("GREEDY",19,"#D8BD86",true),0,1); lowerLayout->addWidget(menuText("CLEANING STRATEGY",7,"#829CA8",true),1,1);
    lowerLayout->addWidget(menuText("R1",19,"#72DACA",true),0,2); lowerLayout->addWidget(menuText("AUTONOMOUS UNIT",7,"#829CA8",true),1,2);
    right->addWidget(lower);
    root->addWidget(leftPanel); root->addWidget(rightPanel,1);

}

void MainMenuWindow::launchMission() {
    mission_=new MainWindow(selectedRoom_);
    connect(mission_,&QObject::destroyed,this,[this]{show();raise();activateWindow();});
    hide(); mission_->show();
}

void MainMenuWindow::showEnvironments() {
    QDialog dialog(this); dialog.setWindowTitle("NOVA | Environment Select"); dialog.setMinimumWidth(480);
    dialog.setStyleSheet("QDialog{background:#0D1B27;color:#EAF2F2;} QLabel{color:#EAF2F2;} QPushButton{background:#1B3040;color:#EAF2F2;border:1px solid #365568;border-radius:8px;padding:12px;font-weight:800;} QPushButton:hover{background:#274657;border-color:#69D6C8;}");
    auto* layout=new QVBoxLayout(&dialog); layout->setContentsMargins(22,22,22,22); layout->addWidget(menuText("CHOOSE YOUR ENVIRONMENT",16,"#78D9CB",true));
    const QStringList names{"Living Room","Kitchen","Bedroom","Bathroom","Dining Room","Home Office"};
    auto* grid=new QGridLayout;
    for(int i=0;i<names.size();++i){auto* b=new QPushButton(QString("%1   /   %2").arg(i+1,2,10,QChar('0')).arg(names[i]));grid->addWidget(b,i/2,i%2);connect(b,&QPushButton::clicked,&dialog,[this,&dialog,i,names]{selectedRoom_=i;previewScene_->setRoomIndex(i);auto* l=findChild<QLabel*>("previewRoomLabel");if(l)l->setText(names[i].toUpper()+QString("  /  %1").arg(i+1,2,10,QChar('0')));dialog.accept();});}
    layout->addLayout(grid); auto* close=new QDialogButtonBox(QDialogButtonBox::Close); connect(close,&QDialogButtonBox::rejected,&dialog,&QDialog::reject); layout->addWidget(close); dialog.exec();
}

void MainMenuWindow::showFieldGuide() {
    QMessageBox box(this); box.setWindowTitle("NOVA | Field Guide"); box.setIcon(QMessageBox::Information);
    box.setText("NOVA R1  /  AUTONOMOUS HOME CARE");
    box.setInformativeText("MISSION\nClean the selected room by reducing its dirt patches to zero.\n\nDECISION ENGINE\nThe Greedy strategy selects the remaining patch with the highest dirt level. The robot navigates to it, cleans it gradually, and updates the battery and progress values.\n\n3D ENVIRONMENT\nA perspective OpenGL scene is generated from 3D room geometry. Drag to orbit and use the mouse wheel to zoom.\n\nThis is a software simulation, not a physical robot controller.");
    box.exec();
}

void MainMenuWindow::showTeam() {
    QMessageBox box(this); box.setWindowTitle("NOVA | Team Roster");
    box.setText("GROUP A-G02  /  THE IRAQI UNIVERSITY");
    box.setInformativeText("امير عاصم هادي علي     A-003\nمحمد عشق صادق صالح       A-033\nحيدر نذير سلطان راضي      A-018\n\nCollege of Engineering\nDepartment of Artificial Intelligence and Robotics\nSecond Stage — Evening Study — Section A");
    box.exec();
}

void MainMenuWindow::showSettings() {
    QDialog dialog(this);
    dialog.setWindowTitle("NOVA | Presentation Settings");
    dialog.setStyleSheet("QDialog{background:#0D1B27;color:#EAF2F2;} QLabel{color:#DCE8E8;} QPushButton{background:#1B3040;color:#EAF2F2;border:1px solid #365568;border-radius:8px;padding:9px 18px;font-weight:800;} QPushButton:hover{background:#274657;border-color:#69D6C8;}");
    auto* layout=new QVBoxLayout(&dialog);
    layout->setContentsMargins(22,22,22,22);
    layout->addWidget(menuText("3D VIEW SETTINGS",15,"#78D9CB",true));
    auto* note=menuText("Mouse drag  : orbit the room camera\nMouse wheel : zoom in / out\nOpenGL      : 3.3 Core Profile",10,"#AFC4C9");
    note->setStyleSheet("background:#122431;border:1px solid #2B4656;border-radius:10px;padding:15px;color:#B7C9CE;line-height:1.5;");
    layout->addWidget(note);
    auto* reset=menuButton("↺   RESET PREVIEW CAMERA");
    connect(reset,&QPushButton::clicked,previewScene_,&Scene3DWidget::resetCamera);
    layout->addWidget(reset);
    auto* close=menuButton("CLOSE");
    connect(close,&QPushButton::clicked,&dialog,&QDialog::accept);
    layout->addWidget(close);
    dialog.exec();
}

void MainMenuWindow::paintEvent(QPaintEvent*) {
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient bg(0,0,width(),height()); bg.setColorAt(0,QColor("#08131F"));bg.setColorAt(.55,QColor("#0D1B28"));bg.setColorAt(1,QColor("#071018"));p.fillRect(rect(),bg);
    QRadialGradient light(width()*.78,height()*.52,height()*.72);light.setColorAt(0,QColor(48,135,133,40));light.setColorAt(1,QColor(48,135,133,0));p.fillRect(rect(),light);
    p.setPen(QPen(QColor(60,104,116,45),1));
    for(int x=0;x<width();x+=48)p.drawLine(x,0,x,height());
    for(int y=0;y<height();y+=48)p.drawLine(0,y,width(),y);
    p.setPen(QPen(QColor(102,216,202,55),1));p.drawLine(0,height()-4,width(),height()-4);
}
