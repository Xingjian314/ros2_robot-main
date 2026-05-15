#include "hybrid_a_star/goal_pose_subscriber.h"

GoalPoseSubscriber2D::GoalPoseSubscriber2D(rclcpp::Node *node, const std::string &topic_name, size_t buff_size) {
    subscriber_ = node->create_subscription<geometry_msgs::msg::PoseStamped>(
            topic_name,
            rclcpp::QoS(rclcpp::KeepLast(static_cast<int>(buff_size))),
            std::bind(&GoalPoseSubscriber2D::MessageCallBack, this, std::placeholders::_1)
    );
}

void GoalPoseSubscriber2D::MessageCallBack(const geometry_msgs::msg::PoseStamped::ConstSharedPtr &goal_pose_ptr) {
    buff_mutex_.lock();
    goal_poses_.emplace_back(goal_pose_ptr);
    buff_mutex_.unlock();
}

void GoalPoseSubscriber2D::ParseData(std::deque<geometry_msgs::msg::PoseStamped::ConstSharedPtr> &pose_data_buff) {
    buff_mutex_.lock();
    if (!goal_poses_.empty()) {
        pose_data_buff.insert(pose_data_buff.end(), goal_poses_.begin(), goal_poses_.end());
        goal_poses_.clear();
    }
    buff_mutex_.unlock();
}
