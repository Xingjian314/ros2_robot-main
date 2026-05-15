#include <QApplication>
#include <rclcpp/rclcpp.hpp>
#include "ros_node.h"
#include "main_window.h"

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);

    QApplication app(argc, argv);
    app.setApplicationName("ui_qt6_ros2");

    auto ros_node = std::make_shared<RosNode>();
    MainWindow window(ros_node);
    window.show();

    int ret = app.exec();
    rclcpp::shutdown();
    return ret;
}
