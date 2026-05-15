#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimer>
#include "ros_node.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(std::shared_ptr<RosNode> ros_node);
    ~MainWindow() = default;

private slots:
    void onForward();
    void onBackward();
    void onLeft();
    void onRight();
    void onStop();
    void onSpeedChanged(int value);
    void onSpinTimer();
    void onImageReceived(const QImage &image);
    void onStatusUpdated(const QString &status);

private:
    void setupUI();
    QPushButton *makeButton(const QString &text);

    std::shared_ptr<RosNode> ros_node_;
    QTimer *spin_timer_;

    QLabel *camera_view_;
    QSlider *speed_slider_;
    QLabel *speed_label_;
    QLabel *status_label_;

    float current_linear_ = 0.0f;
    float current_angular_ = 0.0f;
    float max_speed_ = 3.0f;
};

#endif
