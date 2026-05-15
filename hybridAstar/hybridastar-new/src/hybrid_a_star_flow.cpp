#include "hybrid_a_star/hybrid_a_star_flow.h"

#include <nav_msgs/msg/path.hpp>
#include <visualization_msgs/msg/marker.hpp>
#include <visualization_msgs/msg/marker_array.hpp>
#include <tf2/transform_datatypes.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <tf2/utils.h>

#include "hybrid_a_star/timer.h"

double vehicle_length_;
double vehicle_width_;
double vehicle_rear_dis_;
double wheel_base_;
double steering_angle_;

double Mod2Pi(const double &x) {
    double v = fmod(x, 2 * M_PI);

    if (v < -M_PI) {
        v += 2.0 * M_PI;
    } else if (v > M_PI) {
        v -= 2.0 * M_PI;
    }

    return v;
}

HybridAStarFlow::HybridAStarFlow() : Node("hybrid_a_star_zm0612") {
    double steering_angle = this->declare_parameter("planner.steering_angle", 30.0);
    int steering_angle_discrete_num = this->declare_parameter("planner.steering_angle_discrete_num", 2);
    double wheel_base = this->declare_parameter("planner.wheel_base", 0.8);
    double segment_length = this->declare_parameter("planner.segment_length", 1.0);
    int segment_length_discrete_num = this->declare_parameter("planner.segment_length_discrete_num", 8);
    double steering_penalty = this->declare_parameter("planner.steering_penalty", 1.2);
    double steering_change_penalty = this->declare_parameter("planner.steering_change_penalty", 1.5);
    double reversing_penalty = this->declare_parameter("planner.reversing_penalty", 2.0);
    double shot_distance = this->declare_parameter("planner.shot_distance", 15.0);
    bool reverse_enable = this->declare_parameter("planner.reverse_enable", 0);

    vehicle_length_ = this->declare_parameter("planner.vehicle_length", 2.0);
    vehicle_width_ = this->declare_parameter("planner.vehicle_width", 1.0);
    vehicle_rear_dis_ = this->declare_parameter("planner.vehicle_rear_dis", 0.5);
    wheel_base_ = wheel_base;
    steering_angle_ = steering_angle;

    kinodynamic_astar_searcher_ptr_ = std::make_shared<HybridAStar>(
            steering_angle, steering_angle_discrete_num, segment_length, segment_length_discrete_num, wheel_base_,
            steering_penalty, reversing_penalty, steering_change_penalty, shot_distance, 72, reverse_enable
    );
    costmap_sub_ptr_ = std::make_shared<CostMapSubscriber>(this, "/map", 1);
    init_pose_sub_ptr_ = std::make_shared<InitPoseSubscriber2D>(this, "/initialpose", 1);
    goal_pose_sub_ptr_ = std::make_shared<GoalPoseSubscriber2D>(this, "/move_base_simple/goal", 1);

    path_pub_ = this->create_publisher<nav_msgs::msg::Path>("searched_path", 1);
    spath_pub_ = this->create_publisher<nav_msgs::msg::Path>("searched_path_smoothed", 1);
    spathWithDirection_pub_ = this->create_publisher<nav_msgs::msg::Path>("searched_path_smoothed_with_d", 1);
    searched_tree_pub_ = this->create_publisher<visualization_msgs::msg::Marker>("searched_tree", 1);
    vehicle_path_pub_ = this->create_publisher<visualization_msgs::msg::MarkerArray>("vehicle_path", 1);
    goal_pose_pub_ = this->create_publisher<geometry_msgs::msg::PoseStamped>("goal_pose", 1);
    start_pose_pub_ = this->create_publisher<geometry_msgs::msg::PoseStamped>("start_pose", 1);
    path_forward_pub_ = this->create_publisher<visualization_msgs::msg::MarkerArray>("path_forward", 1);
    path_backward_pub_ = this->create_publisher<visualization_msgs::msg::MarkerArray>("path_backward", 1);

    smoother.initNh(this);
    has_map_ = false;
}

void HybridAStarFlow::Run() {
    ReadData();

    if (!has_map_) {
        if (costmap_deque_.empty()) {
            return;
        }

        current_costmap_ptr_ = costmap_deque_.front();
        costmap_deque_.pop_front();

        const double map_resolution = 0.2;
        kinodynamic_astar_searcher_ptr_->Init(
                current_costmap_ptr_->info.origin.position.x,
                1.0 * current_costmap_ptr_->info.width * current_costmap_ptr_->info.resolution,
                current_costmap_ptr_->info.origin.position.y,
                1.0 * current_costmap_ptr_->info.height * current_costmap_ptr_->info.resolution,
                vehicle_length_, vehicle_width_, vehicle_rear_dis_,
                current_costmap_ptr_->info.resolution,
                map_resolution
        );

        unsigned int map_w = std::floor(current_costmap_ptr_->info.width / map_resolution * current_costmap_ptr_->info.resolution);
        unsigned int map_h = std::floor(current_costmap_ptr_->info.height / map_resolution * current_costmap_ptr_->info.resolution);
        for (unsigned int w = 0; w < map_w; ++w) {
            for (unsigned int h = 0; h < map_h; ++h) {
                auto x = static_cast<unsigned int> ((w + 0.5) * map_resolution
                                                    / current_costmap_ptr_->info.resolution);
                auto y = static_cast<unsigned int> ((h + 0.5) * map_resolution
                                                    / current_costmap_ptr_->info.resolution);

                if (current_costmap_ptr_->data[y * current_costmap_ptr_->info.width + x]) {
                    kinodynamic_astar_searcher_ptr_->SetObstacle(w, h);
                }
            }
        }

        unsigned int map_width = current_costmap_ptr_->info.width;
        bool** binMap;
        binMap = new bool*[map_width];

        for (unsigned int x = 0; x < map_width; x++) { binMap[x] = new bool[map_width]; }

        for (unsigned int x = 0; x < map_width; ++x) {
            for (unsigned int y = 0; y < map_width; ++y) {
                binMap[x][y] = current_costmap_ptr_->data[y * current_costmap_ptr_->info.width + x] ? true : false;
            }
        }

        voronoiDiagram.initializeMap(current_costmap_ptr_->info.width, current_costmap_ptr_->info.width,
                                     current_costmap_ptr_->info.resolution, binMap);
        voronoiDiagram.update();
        // voronoiDiagram.visualize("");  // disabled: would write result.pgm to CWD

        float kappaMax = 1.f / (wheel_base_ * 57.3 / steering_angle_ * 1.1);
        float obsDMax = vehicle_width_ * 0.5 + 0.5;
        float vorObsDMax = vehicle_width_ * 0.5 + 0.5;
        smoother.init(kappaMax, obsDMax, vorObsDMax);

        has_map_ = true;
    }
    costmap_deque_.clear();

    while (HasStartPose() && HasGoalPose()) {
        InitPoseData();

        double start_yaw = tf2::getYaw(current_init_pose_ptr_->pose.pose.orientation);
        double goal_yaw = tf2::getYaw(current_goal_pose_ptr_->pose.orientation);
        Vec3d start_state = Vec3d(
                current_init_pose_ptr_->pose.pose.position.x,
                current_init_pose_ptr_->pose.pose.position.y,
                start_yaw
        );
        Vec3d goal_state = Vec3d(
                current_goal_pose_ptr_->pose.position.x,
                current_goal_pose_ptr_->pose.position.y,
                goal_yaw
        );

        if (kinodynamic_astar_searcher_ptr_->Search(start_state, goal_state)) {
            auto path = kinodynamic_astar_searcher_ptr_->GetPath();
            {
                double path_yaw = atan2((path[1] - path[0])(1), (path[1] - path[0])(0));
                if(abs(start_yaw - path_yaw) > 0.5 * M_PI)  path[0](3) = 0;
            }
            smoother.tracePath(path);

            PublishPath(path);

            PublishVehiclePath(path, vehicle_length_, vehicle_width_, 5u);
            PublishSearchedTree(kinodynamic_astar_searcher_ptr_->GetSearchedTree());
            PublishCurrentStartAndGoal();
            Timer smooth_used_time;
            smoother.smoothPath(voronoiDiagram);
            std::cout << "Smooth the path time(ms): " << smooth_used_time.End() << "\n" << std::endl;
            auto path_smoothed = smoother.getPath();
            PublishPathSmoothed(path_smoothed);
        }

        kinodynamic_astar_searcher_ptr_->Reset();
    }
}

void HybridAStarFlow::ReadData() {
    costmap_sub_ptr_->ParseData(costmap_deque_);
    init_pose_sub_ptr_->ParseData(init_pose_deque_);
    goal_pose_sub_ptr_->ParseData(goal_pose_deque_);
}

void HybridAStarFlow::InitPoseData() {
    current_init_pose_ptr_ = init_pose_deque_.front();
    init_pose_deque_.pop_front();

    current_goal_pose_ptr_ = goal_pose_deque_.front();
    goal_pose_deque_.pop_front();
}

bool HybridAStarFlow::HasGoalPose() {
    return !goal_pose_deque_.empty();
}

bool HybridAStarFlow::HasStartPose() {
    return !init_pose_deque_.empty();
}

geometry_msgs::msg::Quaternion HybridAStarFlow::yawToQuaternion(double yaw) {
    tf2::Quaternion q;
    q.setRPY(0, 0, yaw);
    return tf2::toMsg(q);
}

void HybridAStarFlow::PublishPath(const VectorVec4d &path) {
    nav_msgs::msg::Path nav_path;

    geometry_msgs::msg::PoseStamped pose_stamped;
    for (const auto &pose: path) {
        pose_stamped.header.frame_id = "world";
        pose_stamped.pose.position.x = pose.x();
        pose_stamped.pose.position.y = pose.y();
        pose_stamped.pose.position.z = 0.0;
        pose_stamped.pose.orientation = yawToQuaternion(pose.z());

        nav_path.poses.emplace_back(pose_stamped);
    }

    nav_path.header.frame_id = "world";
    nav_path.header.stamp = this->now();

    path_pub_->publish(nav_path);

    visualization_msgs::msg::MarkerArray path_forward;
    visualization_msgs::msg::MarkerArray path_backward;
    visualization_msgs::msg::Marker path_point_delete;
    path_point_delete.action = visualization_msgs::msg::Marker::DELETEALL;
    path_forward.markers.emplace_back(path_point_delete);
    path_backward.markers.emplace_back(path_point_delete);

    for(unsigned int i = 0; i < path.size(); i += 1)
    {
        visualization_msgs::msg::Marker path_point;

        path_point.header.frame_id = "world";
        path_point.header.stamp = this->now();
        path_point.type = visualization_msgs::msg::Marker::SPHERE;
        path_point.id = static_cast<int>(i);
        path_point.scale.x = 0.1;
        path_point.scale.y = 0.1;
        path_point.scale.z = 0.1;
        path_point.color.a = 1.0;
        path_point.pose.position.x = path[i].x();
        path_point.pose.position.y = path[i].y();
        path_point.pose.position.z = 0;
        path_point.pose.orientation = yawToQuaternion(path[i].z());

        if(path[i](3) > 0.1)
        {
            path_point.color.r = 0.0;
            path_point.color.b = 0.0;
            path_point.color.g = 1.0;
            path_point.action = visualization_msgs::msg::Marker::ADD;
            path_forward.markers.emplace_back(path_point);
        }
        else
        {
            path_point.color.r = 1.0;
            path_point.color.b = 0.0;
            path_point.color.g = 0.0;
            path_point.action = visualization_msgs::msg::Marker::ADD;
            path_backward.markers.emplace_back(path_point);
        }
    }
    path_forward_pub_->publish(path_forward);
    path_backward_pub_->publish(path_backward);
}

void HybridAStarFlow::PublishPathSmoothed(const VectorVec4d &spath) {
    nav_msgs::msg::Path nav_path, nav_pathWithDirection;
    geometry_msgs::msg::PoseStamped pose_stamped, pose_stampedWithDirection;
    for (const auto &pose: spath) {
        pose_stamped.header.frame_id = "world";
        pose_stamped.pose.position.x = pose.x();
        pose_stamped.pose.position.y = pose.y();
        pose_stamped.pose.position.z = 0.0;
        pose_stamped.pose.orientation = yawToQuaternion(pose.z());
        nav_path.poses.emplace_back(pose_stamped);

        pose_stampedWithDirection = pose_stamped;
        pose_stampedWithDirection.pose.position.z = pose(3);
        nav_pathWithDirection.poses.emplace_back(pose_stampedWithDirection);
    }

    nav_path.header.frame_id = "world";
    nav_path.header.stamp = this->now();
    spath_pub_->publish(nav_path);

    nav_pathWithDirection.header.frame_id = "world";
    nav_pathWithDirection.header.stamp = this->now();
    spathWithDirection_pub_->publish(nav_pathWithDirection);
}

void HybridAStarFlow::PublishVehiclePath(const VectorVec4d &path, double width,
                                         double length, unsigned int vehicle_interval) {
    visualization_msgs::msg::MarkerArray vehicle_array;

    for (unsigned int i = 0; i < path.size(); i += vehicle_interval) {
        visualization_msgs::msg::Marker vehicle;

        if (i == 0) {
            vehicle.action = 3;
        }

        vehicle.header.frame_id = "world";
        vehicle.header.stamp = this->now();
        vehicle.type = visualization_msgs::msg::Marker::CUBE;
        vehicle.id = static_cast<int>(i / vehicle_interval);
        vehicle.scale.x = width;
        vehicle.scale.y = length;
        vehicle.scale.z = 0.01;
        vehicle.color.a = 0.1;

        vehicle.color.r = 1.0;
        vehicle.color.b = 0.0;
        vehicle.color.g = 0.0;

        vehicle.pose.position.x = path[i].x();
        vehicle.pose.position.y = path[i].y();
        vehicle.pose.position.z = 0.0;

        vehicle.pose.orientation = yawToQuaternion(path[i].z());
        vehicle_array.markers.emplace_back(vehicle);
    }

    vehicle_path_pub_->publish(vehicle_array);
}

void HybridAStarFlow::PublishSearchedTree(const VectorVec4d &searched_tree) {
    visualization_msgs::msg::Marker tree_list;
    tree_list.header.frame_id = "world";
    tree_list.header.stamp = this->now();
    tree_list.type = visualization_msgs::msg::Marker::LINE_LIST;
    tree_list.action = visualization_msgs::msg::Marker::ADD;
    tree_list.ns = "searched_tree";
    tree_list.scale.x = 0.02;

    tree_list.color.a = 1.0;
    tree_list.color.r = 0;
    tree_list.color.g = 0;
    tree_list.color.b = 0;

    tree_list.pose.orientation.w = 1.0;
    tree_list.pose.orientation.x = 0.0;
    tree_list.pose.orientation.y = 0.0;
    tree_list.pose.orientation.z = 0.0;

    geometry_msgs::msg::Point point;
    for (const auto &i: searched_tree) {
        point.x = i.x();
        point.y = i.y();
        point.z = 0.0;
        tree_list.points.emplace_back(point);

        point.x = i.z();
        point.y = i.w();
        point.z = 0.0;
        tree_list.points.emplace_back(point);
    }

    searched_tree_pub_->publish(tree_list);
}

void HybridAStarFlow::PublishCurrentStartAndGoal()
{
    geometry_msgs::msg::PoseStamped pose;
    pose.header = current_goal_pose_ptr_->header;
    pose.pose = current_goal_pose_ptr_->pose;
    goal_pose_pub_->publish(pose);

    geometry_msgs::msg::PoseStamped pose2;
    pose2.header = current_init_pose_ptr_->header;
    pose2.pose = current_init_pose_ptr_->pose.pose;
    start_pose_pub_->publish(pose2);

    std::cout << "The start is: " << pose2.pose.position.x << ", " << pose2.pose.position.y << ", "
              << tf2::getYaw(pose2.pose.orientation) << std::endl;
    std::cout << "The goal is: " << pose.pose.position.x << ", " << pose.pose.position.y << ", "
              << tf2::getYaw(pose.pose.orientation) << std::endl;
}
