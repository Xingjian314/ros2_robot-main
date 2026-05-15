#include "hybrid_a_star/hybrid_a_star_flow.h"

#include "3rd/backward.hpp"

#include <rclcpp/rclcpp.hpp>

namespace backward {
backward::SignalHandling sh;
}

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<HybridAStarFlow>();

    rclcpp::WallRate rate(10);

    while (rclcpp::ok()) {
        node->Run();

        rclcpp::spin_some(node);
        rate.sleep();
    }

    rclcpp::shutdown();
    return 0;
}
