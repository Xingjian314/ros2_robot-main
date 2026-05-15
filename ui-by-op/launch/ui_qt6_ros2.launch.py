import os
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory


def generate_launch_description():
    pkg_ros_gz_sim = get_package_share_directory('ros_gz_sim')

    home = os.path.expanduser('~')
    world_path = os.path.join(
        home, '.ignition', 'fuel', 'fuel.gazebosim.org',
        'openrobotics', 'worlds', 'prius on sonoma raceway', '1', 'sonoma.sdf'
    )

    gz_sim = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(pkg_ros_gz_sim, 'launch', 'gz_sim.launch.py')),
        launch_arguments={'gz_args': f'-r "{world_path}"'}.items(),
    )

    bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        arguments=['/cmd_vel@geometry_msgs/msg/Twist]gz.msgs.Twist'],
        output='screen'
    )

    image_bridge = Node(
        package='ros_gz_image',
        executable='image_bridge',
        arguments=['front_camera'],
        output='screen'
    )

    ui_node = Node(
        package='ui_qt6_ros2',
        executable='ui_qt6_ros2',
        output='screen'
    )

    return LaunchDescription([
        gz_sim,
        bridge,
        image_bridge,
        ui_node
    ])
