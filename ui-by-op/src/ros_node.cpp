#include "ros_node.h"
#include <cv_bridge/cv_bridge.h>

RosNode::RosNode()
    : QObject(nullptr)
    , node_(std::make_shared<rclcpp::Node>("ui_qt6_ros2"))
{
    cmd_vel_pub_ = node_->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

    auto qos = rclcpp::QoS(rclcpp::KeepLast(1)).best_effort();
    camera_sub_ = node_->create_subscription<sensor_msgs::msg::Image>(
        "/front_camera", qos,
        [this](const sensor_msgs::msg::Image::SharedPtr msg) {
            QImage img = toQImage(msg);
            emit imageReceived(img);
        });

    emit statusUpdated("ROS node initialized");
}

void RosNode::spinOnce()
{
    rclcpp::spin_some(node_);
}

void RosNode::publishCmdVel(float linear_x, float angular_z)
{
    auto msg = geometry_msgs::msg::Twist();
    msg.linear.x = linear_x;
    msg.angular.z = angular_z;
    cmd_vel_pub_->publish(msg);
}

QImage RosNode::toQImage(const sensor_msgs::msg::Image::SharedPtr msg)
{
    try {
        cv_bridge::CvImagePtr cv_ptr = cv_bridge::toCvCopy(msg, sensor_msgs::image_encodings::RGB8);
        return QImage(cv_ptr->image.data, cv_ptr->image.cols, cv_ptr->image.rows,
                      static_cast<int>(cv_ptr->image.step), QImage::Format_RGB888).copy();
    } catch (const std::exception &e) {
        RCLCPP_ERROR(rclcpp::get_logger("RosNode"), "Image conversion failed: %s", e.what());
        return QImage();
    }
}
