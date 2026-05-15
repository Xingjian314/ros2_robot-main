#!/usr/bin/env python3
import os
import sys
import yaml
import numpy as np
import cv2

import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, ReliabilityPolicy, DurabilityPolicy
from nav_msgs.msg import OccupancyGrid


class MapPublisher(Node):
    def __init__(self):
        super().__init__('map_publisher')

        map_yaml_path = self.declare_parameter('yaml_filename', '').get_parameter_value().string_value
        if not map_yaml_path:
            self.get_logger().fatal('yaml_filename parameter is required')
            sys.exit(1)

        map_dir = os.path.dirname(os.path.abspath(map_yaml_path))

        with open(map_yaml_path, 'r') as f:
            meta = yaml.safe_load(f)

        self.resolution = float(meta.get('resolution', 1.0))
        self.origin = [float(v) for v in meta.get('origin', [0.0, 0.0, 0.0])]
        self.negate = meta.get('negate', 0)
        self.occupied_thresh = meta.get('occupied_thresh', 0.65)
        self.free_thresh = meta.get('free_thresh', 0.196)

        img_path = os.path.join(map_dir, meta['image'])
        img = cv2.imread(img_path, cv2.IMREAD_GRAYSCALE)
        if img is None:
            self.get_logger().fatal(f'Cannot load image: {img_path}')
            sys.exit(1)

        self.height, self.width = img.shape

        occ_grid = np.zeros((self.height, self.width), dtype=np.int8)
        occ_grid[:] = -1

        pixel_min = float(img.min())
        pixel_max = float(img.max())
        pixel_range = max(pixel_max - pixel_min, 1.0)

        norm = (img.astype(float) - pixel_min) / pixel_range
        if self.negate:
            prob = norm
        else:
            prob = 1.0 - norm

        occ_grid[prob >= self.occupied_thresh] = 100
        occ_grid[prob <= self.free_thresh] = 0

        msg = OccupancyGrid()
        msg.header.frame_id = 'map'
        msg.info.resolution = self.resolution
        msg.info.width = self.width
        msg.info.height = self.height
        msg.info.origin.position.x = float(self.origin[0])
        msg.info.origin.position.y = float(self.origin[1])
        msg.data = occ_grid.flatten().tolist()

        self.msg = msg

        self.pub = self.create_publisher(
            OccupancyGrid, 'map',
            QoSProfile(
                reliability=ReliabilityPolicy.RELIABLE,
                durability=DurabilityPolicy.TRANSIENT_LOCAL,
                depth=1
            )
        )

        self.timer = self.create_timer(5.0, self.publish_map)
        self.publish_map()

        self.get_logger().info(f'Loaded map: {self.width}x{self.height} @ {self.resolution}m/cell')
        self.get_logger().info(f'Publishing on /map every 5s')

    def publish_map(self):
        self.msg.header.stamp = self.get_clock().now().to_msg()
        self.pub.publish(self.msg)


def main():
    rclpy.init()
    node = MapPublisher()
    rclpy.spin(node)
    rclpy.shutdown()


if __name__ == '__main__':
    main()
