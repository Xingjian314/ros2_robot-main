#include "hybrid_a_star/smoother.h"

#include <iostream>
#include <tf2/transform_datatypes.h>
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>

using namespace DVORONOI;
using namespace SMOOTHER;

rclcpp::Publisher<nav_msgs::msg::Path>::SharedPtr path_pub_;

void Smoother::initNh(rclcpp::Node *node)
{
  path_pub_ = node->create_publisher<nav_msgs::msg::Path>("smoothed_path_iteration", 10);
}

void PublishPathSmoothed(const VectorVec4d &spath) {
    nav_msgs::msg::Path nav_path;

    geometry_msgs::msg::PoseStamped pose_stamped;
    for (const auto &pose: spath) {
        pose_stamped.header.frame_id = "world";
        pose_stamped.pose.position.x = pose.x();
        pose_stamped.pose.position.y = pose.y();
        pose_stamped.pose.position.z = 0.0;
        tf2::Quaternion q;
        q.setRPY(0, 0, pose.z());
        pose_stamped.pose.orientation = tf2::toMsg(q);

        nav_path.poses.emplace_back(pose_stamped);
    }
    std::cout << "------published smoothed?-------" << std::endl;
    nav_path.header.frame_id = "world";
    nav_path.header.stamp = rclcpp::Clock().now();
    path_pub_->publish(nav_path);
}


void Smoother::init(float kappaMax_, float obsDMax_, float vorObsDMax_)
{
  kappaMax = kappaMax_;
  obsDMax = obsDMax_;
  vorObsDMax = vorObsDMax_;
}

Vec2d ort(const Vec2d& a, const Vec2d& b);
float clamp(float n, float lower, float upper) {
  return std::max(lower, std::min(n, upper));
}

inline bool isCusp(const VectorVec4d& path, int i) {
  bool revim2 = path[i - 2](3) > 0.1 ? 1 : 0;
  bool revim1 = path[i - 1](3) > 0.1 ? 1 : 0;
  bool revi   = path[i](3) > 0.1 ? 1 : 0;
  bool revip1 = path[i + 1](3) > 0.1 ? 1 : 0;
  bool revip2 = path[i + 2](3) > 0.1 ? 1 : 0;
  if (revim2 != revim1 || revim1 != revi || revi != revip1|| revip1 != revip2) { return true; }
  return false;
}

void Smoother::smoothPath(DynamicVoronoi& voronoi) {
  this->voronoi = voronoi;
  this->width = voronoi.getSizeX();
  this->height = voronoi.getSizeY();
  int iterations = 0;
  int maxIterations = 500;
  int pathLength = 0;
  pathLength = path.size();
  VectorVec4d newPath = path;

  float totalWeight = wSmoothness + wCurvature + wVoronoi + wObstacle;

  while (iterations < maxIterations) {
    for (int i = 2; i < pathLength - 2; ++i) {
      Vec2d xim2(newPath[i - 2](0), newPath[i - 2](1));
      Vec2d xim1(newPath[i - 1](0), newPath[i - 1](1));
      Vec2d xi  (newPath[i](0)    , newPath[i](1));
      Vec2d xip1(newPath[i + 1](0), newPath[i + 1](1));
      Vec2d xip2(newPath[i + 2](0), newPath[i + 2](1));
      Vec2d correction(0, 0);

      if (isCusp(newPath, i)) {continue; }

      correction = correction - obstacleTerm(xi);

      if (!isOnGrid(xi + correction)) { continue; }

      smoothnessTerm(xim2, xim1, xi, xip1, xip2);
      correction = correction - smoothnessTerm(xim2, xim1, xi, xip1, xip2);
      if (!isOnGrid(xi + correction)) { continue; }

      xi = xi + alpha * correction/totalWeight;
      newPath[i](0) = xi(0);
      newPath[i](1) = xi(1);
      Vec2d Dxi = xi - xim1;
      newPath[i - 1](2) = (std::atan2(Dxi(1), Dxi(0)));
    }
    iterations++;
  }
  path.clear();
  path = newPath;
}

void Smoother::tracePath(const VectorVec4d &pathIn)
{
  path.clear();
  int inter = 1;
  for(size_t i = 0; inter * i < pathIn.size(); i += 1)
  {
    path.push_back(pathIn[inter*i]);
  }
}

Vec2d Smoother::obstacleTerm(const Vec2d& xi) {
  Vec2d gradient(0, 0);
  int x = (int)(xi.x()) / voronoi.resolution;
  int y = (int)(xi.y()) / voronoi.resolution;

  float obsDst = voronoi.getDistance(x, y);

  if (x < width && x >= 0 && y < height && y >= 0) {
    Vec2d obsVct((xi.x()) / voronoi.resolution - voronoi.data[x][y].obstX,
                 (xi.y()) / voronoi.resolution - voronoi.data[x][y].obstY);

    if (obsDst < obsDMax) {
      return gradient = wObstacle * 2 * (obsDst - obsDMax) * obsVct / obsDst;
    }
  }
  return gradient;
}

Vec2d Smoother::curvatureTerm(const Vec2d& xim1, const Vec2d& xi, const Vec2d& xip1) {
  Vec2d gradient;
  Vec2d Dxi = xi - xim1;
  Vec2d Dxip1 = xip1 - xi;
  Vec2d p1, p2;

  float absDxi = Dxi.norm();
  float absDxip1 = Dxip1.norm();

  if (absDxi > 0 && absDxip1 > 0) {
    float Dphi = std::acos(clamp(Dxi.dot(Dxip1) / (absDxi * absDxip1), -1, 1));
    float kappa = Dphi / absDxi;

    if (kappa <= kappaMax) {
      Vec2d zeros;
      return zeros;
    } else {
      float absDxi1Inv = 1 / absDxi;
      float PDphi_PcosDphi = -1 / std::sqrt(1 - std::pow(std::cos(Dphi), 2));
      float u = -absDxi1Inv * PDphi_PcosDphi;
      p1 = ort(xi, -xip1) / (absDxi * absDxip1);
      p2 = ort(-xip1, xi) / (absDxi * absDxip1);
      float s = Dphi / (absDxi * absDxi);
      Vec2d ones(1, 1);
      Vec2d ki = u * (-p1 - p2) - (s * ones);
      Vec2d kim1 = u * p2 - (s * ones);
      Vec2d kip1 = u * p1;

      gradient = wCurvature * (0.25 * kim1 + 0.5 * ki + 0.25 * kip1);

      if (std::isnan(gradient.x()) || std::isnan(gradient.y())) {
        std::cout << "nan values in curvature term" << std::endl;
        Vec2d zeros;
        return zeros;
      } else {
        return gradient;
      }
    }
  } else {
    std::cout << "abs values not larger than 0" << std::endl;
    Vec2d zeros;
    return zeros;
  }
}

Vec2d Smoother::smoothnessTerm(const Vec2d& xim2, const Vec2d& xim1, const Vec2d& xi, const Vec2d& xip1, const Vec2d& xip2) {
  return wSmoothness * (xim2 - 4 * xim1 + 6 * xi - 4 * xip1 + xip2);
}

Vec2d ort(const Vec2d& a, const Vec2d& b)
{
  Vec2d c;
  c = a - b * a.dot(b) / (b(0) * b(0) + b(1) * b(1));
  return c;
}
