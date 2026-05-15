#include "hybrid_a_star/costmap_subscriber.h"

CostMapSubscriber::CostMapSubscriber(rclcpp::Node *node, const std::string &topic_name, size_t buff_size) {
    subscriber_ = node->create_subscription<nav_msgs::msg::OccupancyGrid>(
            topic_name,
            rclcpp::QoS(rclcpp::KeepLast(static_cast<int>(buff_size))),
            std::bind(&CostMapSubscriber::MessageCallBack, this, std::placeholders::_1)
    );
}

void CostMapSubscriber::MessageCallBack(const nav_msgs::msg::OccupancyGrid::ConstSharedPtr &costmap_msg_ptr) {
    buff_mutex_.lock();
    deque_costmap_.emplace_back(costmap_msg_ptr);
    buff_mutex_.unlock();
}

void CostMapSubscriber::ParseData(std::deque<nav_msgs::msg::OccupancyGrid::ConstSharedPtr> &deque_costmap_msg_ptr) {
    buff_mutex_.lock();
    if (!deque_costmap_.empty()) {
        deque_costmap_msg_ptr.insert(deque_costmap_msg_ptr.end(),
                                     deque_costmap_.begin(),
                                     deque_costmap_.end()
        );

        deque_costmap_.clear();
    }
    buff_mutex_.unlock();
}
