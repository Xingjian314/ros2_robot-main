#ifndef ROS_NODE_H
#define ROS_NODE_H

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <QObject>
#include <QImage>

class RosNode : public QObject
{
    Q_OBJECT
public:
    RosNode();
    ~RosNode() = default;

    void spinOnce();
    void publishCmdVel(float linear_x, float angular_z);

signals:
    void imageReceived(const QImage &image);
    void statusUpdated(const QString &status);

private:
    void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg);
    QImage toQImage(const sensor_msgs::msg::Image::SharedPtr msg);

    rclcpp::Node::SharedPtr node_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_pub_;
    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr camera_sub_;
};

#endif
