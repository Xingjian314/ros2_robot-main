#include "hybrid_a_star/init_pose_subscriber.h"

InitPoseSubscriber2D::InitPoseSubscriber2D(rclcpp::Node *node,
                                           const std::string &topic_name,
                                           size_t buff_size) {
    subscriber_ = node->create_subscription<geometry_msgs::msg::PoseWithCovarianceStamped>(
            topic_name,
            rclcpp::QoS(rclcpp::KeepLast(static_cast<int>(buff_size))),
            std::bind(&InitPoseSubscriber2D::MessageCallBack, this, std::placeholders::_1)
    );
}

void InitPoseSubscriber2D::MessageCallBack(
        const geometry_msgs::msg::PoseWithCovarianceStamped::ConstSharedPtr &init_pose_ptr
) {
    buff_mutex_.lock();
    init_poses_.emplace_back(init_pose_ptr);
    buff_mutex_.unlock();
}

void InitPoseSubscriber2D::ParseData(
        std::deque<geometry_msgs::msg::PoseWithCovarianceStamped::ConstSharedPtr> &pose_data_buff
) {
    buff_mutex_.lock();
    if (!init_poses_.empty()) {
        pose_data_buff.insert(pose_data_buff.end(), init_poses_.begin(), init_poses_.end());
        init_poses_.clear();
    }
    buff_mutex_.unlock();
}
