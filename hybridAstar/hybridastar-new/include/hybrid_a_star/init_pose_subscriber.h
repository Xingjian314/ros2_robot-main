#ifndef HYBRID_A_STAR_INIT_POSE_SUBSCRIBER_H
#define HYBRID_A_STAR_INIT_POSE_SUBSCRIBER_H

#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/pose_with_covariance_stamped.hpp>

#include <deque>
#include <mutex>
#include <memory>

class InitPoseSubscriber2D {
public:
    InitPoseSubscriber2D(rclcpp::Node *node, const std::string &topic_name, size_t buff_size);

    void ParseData(std::deque<geometry_msgs::msg::PoseWithCovarianceStamped::ConstSharedPtr> &pose_data_buff);

private:
    void MessageCallBack(const geometry_msgs::msg::PoseWithCovarianceStamped::ConstSharedPtr &init_pose_ptr);

private:
    rclcpp::Subscription<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr subscriber_;
    std::deque<geometry_msgs::msg::PoseWithCovarianceStamped::ConstSharedPtr> init_poses_;

    std::mutex buff_mutex_;
};

#endif
