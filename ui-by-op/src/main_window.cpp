#include "main_window.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QApplication>

MainWindow::MainWindow(std::shared_ptr<RosNode> ros_node)
    : QMainWindow(nullptr)
    , ros_node_(std::move(ros_node))
{
    setWindowTitle("ui_qt6_ros2 — 仿真控制面板");
    resize(960, 640);

    setupUI();

    connect(ros_node_.get(), &RosNode::imageReceived, this, &MainWindow::onImageReceived);
    connect(ros_node_.get(), &RosNode::statusUpdated, this, &MainWindow::onStatusUpdated);

    spin_timer_ = new QTimer(this);
    connect(spin_timer_, &QTimer::timeout, this, &MainWindow::onSpinTimer);
    spin_timer_->start(30);
}

void MainWindow::setupUI()
{
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QHBoxLayout *main_layout = new QHBoxLayout(central);

    camera_view_ = new QLabel(this);
    camera_view_->setMinimumSize(640, 480);
    camera_view_->setAlignment(Qt::AlignCenter);
    camera_view_->setStyleSheet("QLabel { background-color: #1a1a1a; color: #888; font-size: 16px; "
                                "border: 1px solid #333; }");
    camera_view_->setText("Waiting for camera...");
    main_layout->addWidget(camera_view_, 1);

    QVBoxLayout *right_panel = new QVBoxLayout();
    main_layout->addLayout(right_panel);

    QGroupBox *speed_group = new QGroupBox("Speed Control", this);
    QVBoxLayout *speed_layout = new QVBoxLayout(speed_group);

    speed_label_ = new QLabel("0.0 m/s", this);
    speed_label_->setAlignment(Qt::AlignCenter);
    speed_label_->setStyleSheet("font-size: 18px; font-weight: bold;");
    speed_layout->addWidget(speed_label_);

    speed_slider_ = new QSlider(Qt::Horizontal, this);
    speed_slider_->setRange(0, 100);
    speed_slider_->setValue(30);
    speed_slider_->setTickPosition(QSlider::TicksBelow);
    speed_slider_->setTickInterval(10);
    speed_layout->addWidget(speed_slider_);

    right_panel->addWidget(speed_group);

    QGroupBox *ctrl_group = new QGroupBox("Controls", this);
    QGridLayout *ctrl_grid = new QGridLayout(ctrl_group);

    QPushButton *btn_forward = makeButton("▲\nForward");
    QPushButton *btn_left = makeButton("◀\nLeft");
    QPushButton *btn_stop = makeButton("■\nStop");
    QPushButton *btn_right = makeButton("▶\nRight");
    QPushButton *btn_backward = makeButton("▼\nBackward");

    btn_stop->setStyleSheet("QPushButton { background-color: #cc3333; color: white; font-size: 14px; "
                            "padding: 15px; border-radius: 6px; }"
                            "QPushButton:hover { background-color: #ee4444; }");

    ctrl_grid->addWidget(btn_forward, 0, 1);
    ctrl_grid->addWidget(btn_left, 1, 0);
    ctrl_grid->addWidget(btn_stop, 1, 1);
    ctrl_grid->addWidget(btn_right, 1, 2);
    ctrl_grid->addWidget(btn_backward, 2, 1);

    right_panel->addWidget(ctrl_group);

    connect(btn_forward, &QPushButton::pressed, this, &MainWindow::onForward);
    connect(btn_backward, &QPushButton::pressed, this, &MainWindow::onBackward);
    connect(btn_left, &QPushButton::pressed, this, &MainWindow::onLeft);
    connect(btn_right, &QPushButton::pressed, this, &MainWindow::onRight);
    connect(btn_stop, &QPushButton::pressed, this, &MainWindow::onStop);
    connect(speed_slider_, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

    onSpeedChanged(speed_slider_->value());

    QGroupBox *info_group = new QGroupBox("Status", this);
    QVBoxLayout *info_layout = new QVBoxLayout(info_group);
    status_label_ = new QLabel("Initializing...", this);
    status_label_->setWordWrap(true);
    info_layout->addWidget(status_label_);
    right_panel->addWidget(info_group);

    right_panel->addStretch();
}

QPushButton *MainWindow::makeButton(const QString &text)
{
    QPushButton *btn = new QPushButton(text, this);
    btn->setMinimumSize(80, 60);
    btn->setStyleSheet(
        "QPushButton { background-color: #444; color: white; font-size: 13px; "
        "padding: 10px; border-radius: 6px; border: 1px solid #666; }"
        "QPushButton:hover { background-color: #666; }"
        "QPushButton:pressed { background-color: #2288ff; }");
    return btn;
}

void MainWindow::onForward()
{
    current_linear_ = max_speed_;
    current_angular_ = 0.0f;
    ros_node_->publishCmdVel(current_linear_, current_angular_);
    status_label_->setText(QString("Moving forward: %1 m/s").arg(current_linear_, 0, 'f', 1));
}

void MainWindow::onBackward()
{
    current_linear_ = -max_speed_ * 0.5f;
    current_angular_ = 0.0f;
    ros_node_->publishCmdVel(current_linear_, current_angular_);
    status_label_->setText(QString("Moving backward: %1 m/s").arg(current_linear_, 0, 'f', 1));
}

void MainWindow::onLeft()
{
    current_linear_ = max_speed_ * 0.5f;
    current_angular_ = 0.5f;
    ros_node_->publishCmdVel(current_linear_, current_angular_);
    status_label_->setText(QString("Turning left"));
}

void MainWindow::onRight()
{
    current_linear_ = max_speed_ * 0.5f;
    current_angular_ = -0.5f;
    ros_node_->publishCmdVel(current_linear_, current_angular_);
    status_label_->setText(QString("Turning right"));
}

void MainWindow::onStop()
{
    current_linear_ = 0.0f;
    current_angular_ = 0.0f;
    ros_node_->publishCmdVel(0.0f, 0.0f);
    status_label_->setText("Stopped");
}

void MainWindow::onSpeedChanged(int value)
{
    max_speed_ = 3.0f * value / 100.0f;
    speed_label_->setText(QString("%1 m/s").arg(max_speed_, 0, 'f', 1));
}

void MainWindow::onSpinTimer()
{
    ros_node_->spinOnce();
}

void MainWindow::onImageReceived(const QImage &image)
{
    if (image.isNull()) return;
    QPixmap pix = QPixmap::fromImage(image);
    camera_view_->setPixmap(pix.scaled(camera_view_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void MainWindow::onStatusUpdated(const QString &status)
{
    status_label_->setText(status);
}
