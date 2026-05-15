# Hybrid A* 项目完整分析

## 一、项目概述

- **语言**: C++11/14
- **构建系统**: CMake + catkin (ROS 1，Melodic/Noetic)
- **包名**: `hybrid_a_star_zm0612`
- **参考论文**: Dolgov et al., "Practical Search Techniques in Path Planning for Autonomous Driving" (2008)
- **应用场景**: 2D 平面上的自动驾驶路径规划（阿克曼转向车辆）

---

## 二、项目结构

```
hybridAstar/
├── app/hybrid_a_star_zm0612.cpp     # ROS 节点入口
├── include/hybrid_a_star/
│   ├── hybrid_a_star.h              # 核心算法类
│   ├── hybrid_a_star_flow.h         # ROS 流程控制
│   ├── state_node.h                 # 搜索节点结构
│   ├── type.h                       # Eigen 类型别名
│   ├── rs_path.h                    # Reeds-Shepp 路径
│   ├── dubins.h                     # Dubins 曲线
│   ├── smoother.h                   # 梯度下降平滑器
│   ├── dynamicvoronoi.h            # 动态维诺图
│   ├── bucketedqueue.h             # 桶优先队列
│   ├── costmap_subscriber.h        # ROS costmap 订阅
│   ├── init_pose_subscriber.h      # 起点订阅
│   ├── goal_pose_subscriber.h      # 终点订阅
│   ├── display_tools.h             # RViz 可视化
│   ├── timer.h                     # 计时器
│   └── trajectory_optimizer.h      # 轨迹优化模板
├── src/                            # 对应实现文件
├── launch/                         # ROS launch 配置
├── maps/                           # 地图文件
├── model/car_model/                # 3D 车辆模型 + URDF
├── rviz/                           # RViz 配置
└── CMakeLists.txt                  # 构建配置
```

---

## 三、核心算法原理 (Hybrid A*)

### 3.1 状态空间

**搜索空间**: 3 维连续空间 `(x, y, θ)`，其中：
- `(x, y)` — 车辆后轴中心在全局坐标系下的位置
- `θ` — 车辆朝向角 (偏航角 yaw)，范围 `[-π, π]`

**离散化方式** (`State2Index`, hybrid_a_star.cpp:343)：
- `x, y` — 由 `STATE_GRID_RESOLUTION_` 控制离散分辨率
- `θ` — 由 `ANGULAR_RESOLUTION_ = 360° / grid_size_phi` 控制，默认 `grid_size_phi=72`，即 5° 一个离散间隔
- 离散索引存储在 `Vec3i grid_index_` 中

### 3.2 核心数据结构

| 结构 | 作用 |
|------|------|
| `state_node_map_[X][Y][PHI]` | 3D 指针数组，标记每个离散cell是否被访问/关闭，存 `StateNode*` |
| `openset_` (`std::multimap<double, StateNode::Ptr>`) | 按 f_cost 排序的优先队列（open set） |
| `StateNode` | 包含 `state_`(连续位姿)、`grid_index_`(离散索引)、`g_cost_`、`f_cost_`、`parent_node_`、`direction_`(前进/后退)、`steering_grade_`、`intermediate_states_`(子步路径) |
| `map_data_` | 一维 `uint8_t[]` 二进制占据栅格 |

### 3.3 搜索流程 (`Search()`, hybrid_a_star.cpp:520)

```
Search(start_state, goal_state):
  1. 离散化起点和终点，创建 start_node / goal_node
  2. 将 start_node 加入 openset_，f_cost = h_cost
  
  3. while openset_ 不为空:
     a. 弹出 f_cost 最小的节点 → 标记为 IN_CLOSESET
     
     b. 如果当前节点到终点的欧氏距离 ≤ shot_distance_ (默认15m):
        - 尝试 AnalyticExpansions():
          使用 Reeds-Shepp(可倒车) 或 Dubins(仅前进) 曲线直接连接当前→终点
        - 如果无碰撞 → 搜索成功，提取路径返回
     
     c. 如果 Analytic 扩展失败:
        - 调用 GetNeighborNodes() 扩展邻居:
          对每个离散转向角 φ ∈ {-max, ..., 0, ..., +max}:
            前向: 用运动自行车模型积分 segment_length_，每步碰撞检测
            后向: 同上，步长为负
        - 对每个邻居:
          计算 g_cost (= segment_length_ × 各种penalty)
          计算 h_cost (L1 或 RS/Dubins 距离)
          检查 state_node_map_ 中该cell是否被访问/在open中/在close中
          插入或更新 openset_
     
     d. 超过 50000 次迭代 → 搜索失败

  4. 提取路径: 从 goal 沿 parent_node_ 反向遍历
```

### 3.4 状态转移模型 (`DynamicModel()`, hybrid_a_star.cpp:426)

自行车运动学模型 (后轴中心为参考点):
```
x'  = x + step_size * cos(θ)
y'  = y + step_size * sin(θ)
θ'  = θ + step_size / wheel_base * tan(φ)
```
其中 `φ` 是转向角，`wheel_base` 是轴距。

### 3.5 邻居扩展 (`GetNeighborNodes()`, hybrid_a_star.cpp:361)

- 离散转向角数量: `steering_discrete_num_` (默认 2)，总共 `2*N+1 = 5` 个方向
- 每个方向前向 + 后向（如果 `reverse_enable=1`）
- 每个 segment 细分为 `segment_length_discrete_num_` (默认 8) 个子步
- 每子步调用 `CheckCollision()` 碰撞检测

### 3.6 碰撞检测 (`CheckCollision()`, hybrid_a_star.cpp:189)

- 车辆近似为矩形，由 4 个角点定义
- 使用旋转矩阵将车身转换到位姿 `(x, y, θ)`
- 对 4 条边分别用 Bresenham 线算法 (`LineCheck()`) 遍历所有经过的栅格
- 检查是否有 obstacle（map_data_ 中值为 1）

### 3.7 代价函数

**g_cost** (`ComputeG()`, hybrid_a_star.cpp:484):
```
g = segment_length_
  × (steering_penalty_ if steering_grade != 0 else 1)
  × (steering_change_penalty_ if steering_grade changed else 1)
  × (reversing_penalty_ if direction == BACKWARD else 1)
```

**h_cost** (`ComputeH()`, hybrid_a_star.cpp:449):
- 远距离 (≥ 3×shot_distance_): 使用 L1 (Manhattan) 距离
- **近距离** (< 3×shot_distance_): 使用无碰撞情况的 Reeds-Shepp/Dubins 曲线长度作为启发式 —— 这是 Hybrid A* 的关键创新：启发式考虑了运动学约束但不考虑障碍物

### 3.8 Analytic Expansions (hybrid_a_star.cpp:762)

当当前节点距离终点很近时（`≤ shot_distance_`），尝试用 RS/Dubins 曲线直接连接，并对整条曲线做碰撞检测。如果成功，搜索立即终止。这是大幅加速搜索的关键优化。

### 3.9 路径平滑 (`Smoother::smoothPath()`, smoother.cpp:77)

梯度下降法，500 次迭代优化，最小化 4 项代价（实际只用了 2 项）:
1. **`obstacleTerm`**: 将路径推离障碍物（使用 Voronoi 梯度场）
2. **`smoothnessTerm`**: 使路径点等距分布，`wSmoothness * (x_{i-2} - 4x_{i-1} + 6x_i - 4x_{i+1} + x_{i+2})` 
3. **`curvatureTerm`**: (weight=0，禁用)
4. **`voronoiTerm`**: (weight=0，禁用)

### 3.10 Reeds-Shepp 路径 (`rs_path.cpp`)

实现了 Reeds & Shepp (1990) 论文中 18 种路径类型:
- **CSC**: 曲线-直线-曲线 (LpSpLp, LpSpRp 等 8 种对称形式)
- **CCC**: 曲线-曲线-曲线 (LpRmL 等 8 种)
- **CCCC**: 4 段曲线
- **CCSC**: 曲线-曲线-直线-曲线
- **CCSCC**: 曲线-曲线-直线-曲线-曲线

每种路径对应 `RS_path_segment_type[18][5]` 中的一种类型。最终选择长度最短的路径。

### 3.11 Dubins 路径 (`dubins.h`)

Andrew Walker 的 Dubins 曲线库，支持 LSL、LSR、RSL、RSR、RLR、LRL 六种类型。当 `reverse_enable=0` 时使用。

### 3.12 Dynamic Voronoi (`dynamicvoronoi.h`)

基于 B. Lau, C. Sprunk, W. Burgard (IROS 2010) 的方法:
- 使用 Bucket Priority Queue 进行 BFS 传播
- 增量更新距离变换和 Voronoi 骨架
- 为 smoother 的 obstacleTerm 提供障碍物距离场和梯度方向

### 3.13 ROS 流程 (`HybridAStarFlow`, hybrid_a_star_flow.cpp)

```
Run():
  1. 读取 costmap (OccupancyGrid) → 初始化 planner + Voronoi (一次)
  2. 在循环中等待 RViz 的 2D Pose Estimate (起点) 和 2D Nav Goal (终点)
  3. 调用 HybridAStar::Search()
  4. 发布原始路径 (绿色)、搜索树、车辆模型
  5. 调用 Smoother::smoothPath() 平滑
  6. 发布平滑后路径 (红色)，区分前进(绿球)/后退(红球)
  7. Reset() 等待下一组起点终点
```

---

## 四、关键参数 (launch 文件)

| 参数 | 默认值 | 含义 |
|------|--------|------|
| `steering_angle` | 30.0° | 最大转向角 |
| `steering_angle_discrete_num` | 2 | 每侧离散转向数 |
| `wheel_base` | 0.8 m | 轴距 |
| `segment_length` | 1.0 m | 运动基元长度 |
| `segment_length_discrete_num` | 8 | 每段离散子步数（碰撞检测粒度） |
| `steering_penalty` | 1.2 | 转向代价系数 |
| `steering_change_penalty` | 1.5 | 变向代价系数 |
| `reversing_penalty` | 1.5 (但代码设2.0) | 倒车代价系数 |
| `shot_distance` | 15.0 m | Analytic 扩展触发距离 |
| `reverse_enable` | 1 | 是否允许倒车 |
| `vehicle_length` | 3.0 m | 车身长度 |
| `vehicle_width` | 1.5 m | 车身宽度 |
| `vehicle_rear_dis` | 0.5 m | 后悬长度 |

---

## 五、扩展到 3D 路径搜索的关键观察

### 5.1 需要修改的核心模块

| 模块 | 当前(2D) | 扩展到 3D 的考虑 |
|------|----------|-----------------|
| **状态空间** | `(x, y, θ)` — 3 维 | → `(x, y, z, roll, pitch, yaw)` — 6 维，或至少 `(x, y, z, θ)` — 4 维 |
| **状态离散化** | 3D grid `[X][Y][PHI]` | → 需要更高维的 grid（难以直接推广，需考虑稀疏表示如哈希表） |
| **运动模型** | 自行车模型 `tan(φ)` | → 需增加俯仰/滚转自由度的动力学，如四旋翼或 AUV 模型 |
| **碰撞检测** | 2D 矩形 + Bresenham 线 | → 3D 包围盒 + 体素碰撞检测 |
| **启发函数** | L1 + RS/Dubins 曲线 | → L1 仍可用；但 RS 曲线是 2D 的，3D 需替换（如 Dubins 飞机模型或直接 L1/L2） |
| **Analytic 扩展** | Reeds-Shepp (2D 车) | → 3D 中需对应闭合形式路径（如螺旋线、Helix 或 Dubins Airplane） |
| **平滑器** | 2D 梯度下降 | → 3D 梯度下降，曲率约束扩展为 3D 曲率 |
| **Voronoi** | 2D Voronoi | → 3D Voronoi / 距离场（VDI）或直接使用 Euclidean Signed Distance Field |
| **可视化** | RViz 2D | → 可能需要 Gazebo 或更复杂的 3D 可视化 |
| **参数维度** | 5 个转向离散值 | → 3D 中每个轴各自有控制输入离散 |

### 5.2 "维度灾难" 问题

当前 3D 状态空间 `[X][Y][YAW]` 使用 3D 数组。扩展到 6D 将导致指数级增长。建议方案：
1. **使用 `std::unordered_map`** 替代 3D 数组作为 visited 集合
2. **降低状态维度**: 如 3D 车辆仅在平坦地面时仍可用 `(x, y, z, yaw)`，俯仰/滚转可通过路径点插值获得
3. **多分辨率 / 分层规划**: 先做粗略的 3D A* 再做精细的 Hybrid A*

### 5.3 具体应用场景的差异（需用户确认）

| 维度 | 具体含义 | 需确认 |
|------|----------|--------|
| z | 高度 | 飞行器(UAV)/水下(AUV)/地面起伏车辆(3D terrain)？ |
| roll, pitch | 姿态角 | 是否必须？还是只关心 z？ |
| 运动模型 | 新的控制空间 | 四旋翼？固定翼？3D 车辆？AUV？ |
| 障碍物表示 | 3D 体素地图 | 来自 OctoMap / TSDF / 点云？ |

---

## 六、当前代码中的已知问题

1. **Smoother 分辨率不匹配** (smoother.cpp:124-125): `obstacleTerm` 中坐标除以 `voronoi.resolution`，但 Voronoi 和路径坐标的分辨率可能不一致
2. **内存泄漏风险** (hybrid_a_star.cpp:624): 注释标注 `// TODO: This will cause a memory leak`
3. **Smoothness 公式与论文不同** (smoother.cpp:138): 代码中注释 `// 这里的smoothness的计算跟论文不同`
4. **wCurvature=0** (smoother.h:93): 曲率约束未生效
5. **wVoronoi=0** (smoother.h:91): Voronoi 项未实现
6. **无单元测试**: 项目没有任何测试文件
