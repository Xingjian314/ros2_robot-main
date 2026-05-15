#ifndef HYBRID_A_STAR_HYBRID_A_STAR_FLOW_H
#define HYBRID_A_STAR_HYBRID_A_STAR_FLOW_H

#include "hybrid_a_star.h"
#include "costmap_subscriber.h"
#include "init_pose_subscriber.h"
#include "goal_pose_subscriber.h"
#include "dynamicvoronoi.h"
#include "smoother.h"

#include <rclcpp/rclcpp.hpp>
#include <nav_msgs/msg/path.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <geometry_msgs/msg/pose_with_covariance_stamped.hpp>
#include <visualization_msgs/msg/marker.hpp>
#include <visualization_msgs/msg/marker_array.hpp>

class HybridAStarFlow : public rclcpp::Node {
public:
    HybridAStarFlow();

    void Run();

private:
    void InitPoseData();

    void ReadData();

    bool HasStartPose();

    bool HasGoalPose();

    void PublishPath(const VectorVec4d &path);
    void PublishPathSmoothed(const VectorVec4d &spath);
    void PublishSearchedTree(const VectorVec4d &searched_tree);

    void PublishVehiclePath(const VectorVec4d &path, double width,
                            double length, unsigned int vehicle_interval);

    void PublishCurrentStartAndGoal();

    static geometry_msgs::msg::Quaternion yawToQuaternion(double yaw);

private:
    std::shared_ptr<HybridAStar> kinodynamic_astar_searcher_ptr_;
    std::shared_ptr<CostMapSubscriber> costmap_sub_ptr_;
    std::shared_ptr<InitPoseSubscriber2D> init_pose_sub_ptr_;
    std::shared_ptr<GoalPoseSubscriber2D> goal_pose_sub_ptr_;

    rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr path_pub_;
    rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr spath_pub_;
    rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr spathWithDirection_pub_;
    rclcpp::Publisher<visualization_msgs::msg::Marker>::SharedPtr searched_tree_pub_;
    rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr vehicle_path_pub_;
    rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr goal_pose_pub_;
    rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr start_pose_pub_;
    rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr path_forward_pub_;
    rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr path_backward_pub_;

    DVORONOI::DynamicVoronoi voronoiDiagram;
    SMOOTHER::Smoother smoother;

    std::deque<geometry_msgs::msg::PoseWithCovarianceStamped::ConstSharedPtr> init_pose_deque_;
    std::deque<geometry_msgs::msg::PoseStamped::ConstSharedPtr> goal_pose_deque_;
    std::deque<nav_msgs::msg::OccupancyGrid::ConstSharedPtr> costmap_deque_;

    geometry_msgs::msg::PoseWithCovarianceStamped::ConstSharedPtr current_init_pose_ptr_;
    geometry_msgs::msg::PoseStamped::ConstSharedPtr current_goal_pose_ptr_;
    nav_msgs::msg::OccupancyGrid::ConstSharedPtr current_costmap_ptr_;

    bool has_map_{};
};

#endif
