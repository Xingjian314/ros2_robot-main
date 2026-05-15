#ifndef SMOOTHER_H
#define SMOOTHER_H

#include <cmath>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <nav_msgs/msg/path.hpp>

#include "dynamicvoronoi.h"
#include "state_node.h"

namespace SMOOTHER {

class Smoother {
 public:
  Smoother() {}
  void init(float kappaMax_, float obsDMax_, float vorObsDMax_);
  void initNh(rclcpp::Node *node);
  void smoothPath(DVORONOI::DynamicVoronoi& voronoi);
  void tracePath(const VectorVec4d &pathIn);
  VectorVec4d getPath() {return path;}
  Vec2d obstacleTerm(const Vec2d& xi);
  Vec2d curvatureTerm(const Vec2d& xi0, const Vec2d& xi1, const Vec2d& xi2);
  Vec2d smoothnessTerm(const Vec2d& xim2, const Vec2d& xim1, const Vec2d& xi, const Vec2d& xip1, const Vec2d& xip2);

  bool isOnGrid(const Vec2d& vec) {
    if (vec.x() >= 0 && vec.x() < width &&
        vec.y() >= 0 && vec.y() < height) {
      return true;
    }
    return false;
  }

 private:
  float kappaMax;
  float obsDMax;
  float vorObsDMax;

  float alpha = 0.15;
  float wObstacle = 0.1;
  float wVoronoi = 0;
  float wCurvature = 0.0;
  float wSmoothness = 0.3;

  DVORONOI::DynamicVoronoi voronoi;
  int width;
  int height;

  VectorVec4d path;
};

}  // namespace SMOOTHER

#endif
