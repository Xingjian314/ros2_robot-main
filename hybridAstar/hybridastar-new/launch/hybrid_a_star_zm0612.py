import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    pkg_dir = get_package_share_directory('hybrid_a_star_zm0612')

    car_model_dir = os.path.join(pkg_dir, 'model', 'car_model')
    map_yaml_path = os.path.join(pkg_dir, 'maps', 'map.yaml')
    urdf_path = os.path.join(car_model_dir, 'default.urdf')
    rviz_config_path = os.path.join(pkg_dir, 'rviz', 'display_hybrid_astar.rviz')

    with open(urdf_path, 'r') as f:
        robot_desc = f.read()
    robot_desc = robot_desc.replace(
        'CAR_original.dae',
        os.path.join(car_model_dir, 'CAR_original.dae')
    )

    map_publisher = Node(
        package='hybrid_a_star_zm0612',
        executable='map_publisher.py',
        name='map_publisher',
        parameters=[{'yaml_filename': map_yaml_path}],
        output='screen',
    )

    static_tf = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='link1_broadcaster',
        arguments=[
            '--x', '0', '--y', '0', '--z', '0',
            '--roll', '0', '--pitch', '0', '--yaw', '0',
            '--frame-id', 'world', '--child-frame-id', 'map',
        ],
        output='screen',
    )

    robot_state_publisher = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        parameters=[{'robot_description': robot_desc}],
        output='screen',
    )

    rviz2 = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        arguments=['-d', rviz_config_path],
        output='screen',
    )

    hybrid_astar = Node(
        package='hybrid_a_star_zm0612',
        executable='hybrid_a_star_zm0612',
        name='hybrid_a_star_zm0612',
        output='screen',
    )

    return LaunchDescription([
        map_publisher,
        static_tf,
        robot_state_publisher,
        rviz2,
        hybrid_astar,
    ])
