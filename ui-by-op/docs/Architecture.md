# ui_qt6_ros2 — Architecture

## Project Structure

```
ui_qt6_ros2/
├── CMakeLists.txt              # Build configuration
│   ├── ament_cmake project
│   ├── Dependencies: rclcpp, cv_bridge, sensor_msgs, geometry_msgs, Qt6::Widgets, OpenCV
│   ├── CMAKE_AUTOMOC ON (auto-handle Q_OBJECT meta-object compilation)
│   └── Install: executable → lib/ui_qt6_ros2/, launch/ → share/ui_qt6_ros2/
│
├── package.xml                 # Package manifest
│   ├── Build dependencies: rclcpp, sensor_msgs, geometry_msgs, cv_bridge, OpenCV, Qt6
│   └── Runtime dependencies: ros_gz_bridge, ros_gz_image, ros_gz_sim
│
├── resource/
│   └── ui_qt6_ros2             # Ament index resource marker (empty file for package discovery)
│
├── launch/
│   └── ui_qt6_ros2.launch.py   # One-click launch file
│       ├── gz_sim.launch.py → Gazebo (prius_sonoma.sdf)
│       ├── parameter_bridge → /cmd_vel (ROS→GZ, Twist)
│       ├── image_bridge → front_camera (GZ→ROS, Image)
│       └── ui_qt6_ros2 node → Qt UI
│
├── docs/
│   └── Architecture.md         # This file
│
└── src/
    ├── main.cpp                # Entry point
    │   ├── rclcpp::init + QApplication init
    │   ├── Create RosNode + MainWindow
    │   └── app.exec() → rclcpp::shutdown()
    │
    ├── ros_node.h              # ROS node wrapper (QObject)
    │   ├── publishCmdVel(linear.x, angular.z)
    │   ├── spinOnce() — called by QTimer
    │   ├── signal: imageReceived(QImage)
    │   └── signal: statusUpdated(QString)
    │
    ├── ros_node.cpp             # ROS communication implementation
    │   ├── /cmd_vel publisher (KeepLast 10, reliable)
    │   ├── /front_camera subscriber (KeepLast 1, best_effort)
    │   └── toQImage(): sensor_msgs/Image → cv_bridge → QImage (RGB888)
    │
    ├── main_window.h            # Main window declaration
    │   ├── Layout: camera view + control panel
    │   ├── Button slots: Forward/Backward/Left/Right/Stop
    │   └── QTimer @30Hz → spinOnce()
    │
    └── main_window.cpp          # UI implementation
        ├── Left: camera QLabel (640×480, auto-scale)
        ├── Right: speed slider (0~3 m/s) + D-pad button grid
        └── Status bar: current action and connection status
```

## Communication Topology

```
Gazebo Prius                   ROS 2 Topics                  Qt UI
┌──────────────┐    bridge     ┌────────────────┐   rclcpp   ┌──────────────────┐
│  /cmd_vel     │ ←────────── │  /cmd_vel       │ ←─publish─│  Direction Buttons│
│  Ackermann    │  ROS → GZ   │  geometry_msgs  │           │  onForward()      │
│  Steering     │   [dir: ]   │  /Twist         │           │  onLeft()         │
│  Plugin       │              │                 │           │  onStop()         │
├──────────────┤              ├────────────────┤           ├──────────────────┤
│  front_camera │ ──────────→ │  /front_camera  │ ──sub───→│  camera_view_     │
│  sensor       │  GZ → ROS   │  sensor_msgs    │ toQImage │  QLabel → QPixmap │
│  30fps 800×800│ image_bridge│  /Image         │          │  auto-scale       │
└──────────────┘              └────────────────┘           └──────────────────┘
```

## Key Design Decisions

### Threading Model
- **Single-threaded polling**: QTimer at 30Hz calls `rclcpp::spin_some()`, avoiding mutex/signal complexity
- All ROS callbacks execute in Qt's main event loop thread, safe for direct UI updates

### Bridge Direction Markers
- `]` = ROS → GZ (ROS publishes, Gazebo subscribes)
- `[` = GZ → ROS (Gazebo publishes, ROS subscribes)
- Used in `ros_gz_bridge::parameter_bridge` argument syntax

### Image Pipeline
```
Gazebo camera sensor (R8G8B8)
  → ros_gz_image::image_bridge (Gazebo→ROS)
    → sensor_msgs/Image on /front_camera (best_effort QoS)
      → cv_bridge::toCvCopy (rgb8)
        → QImage::Format_RGB888
          → QLabel::setPixmap (scaled KeepAspectRatio)
```

### Control Logic
| Button | linear.x | angular.z | Effect |
|---|---|---|---|
| Forward | `max_speed` (0~3 m/s) | 0 | Straight line |
| Backward | `-max_speed * 0.5` | 0 | Reverse |
| Left | `max_speed * 0.5` | 0.5 | Forward-left turn |
| Right | `max_speed * 0.5` | -0.5 | Forward-right turn |
| Stop | 0 | 0 | Brake |

Prius uses Ackermann steering: `angular.z` maps to steering angle (limit ±0.5 rad).
