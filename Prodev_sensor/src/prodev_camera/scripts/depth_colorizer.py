#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Publish RGB and grayscale views of the simulated 32FC1 depth stream."""

import math

import numpy as np
import rclpy
from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data
from sensor_msgs.msg import Image


def depth_to_visuals(values, near_m, far_m):
    """Return mono8 and rgb8 visualizations, with invalid pixels set to black."""
    valid = np.isfinite(values) & (values >= near_m) & (values <= far_m)
    normalized = np.zeros(values.shape, dtype=np.float32)
    normalized[valid] = (far_m - values[valid]) / (far_m - near_m)
    normalized = np.clip(normalized, 0.0, 1.0)

    # Reserve zero for invalid pixels so every valid in-range sample remains visible.
    gray = np.zeros(values.shape, dtype=np.uint8)
    gray[valid] = 1 + np.rint(normalized[valid] * 254.0).astype(np.uint8)

    colors = DepthColorizer._turbo_like(normalized)
    colors[~valid] = 0
    return gray, colors


class DepthColorizer(Node):
    """Convert metric depth to an RGB visualization without changing raw depth."""

    def __init__(self):
        super().__init__('d455_depth_colorizer')
        self.declare_parameter('input_topic', '/d455/depth/image_rect_raw')
        self.declare_parameter('output_topic', '/d455/depth/image_color')
        self.declare_parameter('mono_topic', '/d455/depth/image_mono')
        self.declare_parameter('near_m', 0.4)
        self.declare_parameter('far_m', 10.0)

        self.input_topic = str(self.get_parameter('input_topic').value)
        self.output_topic = str(self.get_parameter('output_topic').value)
        self.mono_topic = str(self.get_parameter('mono_topic').value)
        self.near_m = float(self.get_parameter('near_m').value)
        self.far_m = float(self.get_parameter('far_m').value)
        if not (math.isfinite(self.near_m) and math.isfinite(self.far_m)):
            raise ValueError('near_m and far_m must be finite')
        if self.near_m <= 0.0 or self.far_m <= self.near_m:
            raise ValueError('far_m must be greater than near_m, and near_m must be positive')

        self.publisher = self.create_publisher(Image, self.output_topic, qos_profile_sensor_data)
        self.mono_publisher = self.create_publisher(
            Image, self.mono_topic, qos_profile_sensor_data)
        self.subscription = self.create_subscription(
            Image, self.input_topic, self._on_depth, qos_profile_sensor_data)

    def _on_depth(self, message):
        if message.encoding != '32FC1':
            self.get_logger().warning(
                f'Expected 32FC1 on {self.input_topic}, received {message.encoding}',
                throttle_duration_sec=5.0)
            return

        dtype = np.dtype('>f4' if message.is_bigendian else '<f4')
        values = np.frombuffer(message.data, dtype=dtype)
        row_values = message.step // dtype.itemsize
        expected = message.height * row_values
        if values.size < expected or row_values < message.width:
            self.get_logger().warning('Received depth image has an invalid row stride',
                                      throttle_duration_sec=5.0)
            return
        values = values[:expected].reshape(message.height, row_values)[:, :message.width]

        gray, colors = depth_to_visuals(values, self.near_m, self.far_m)

        mono_output = Image()
        mono_output.header = message.header
        mono_output.height = message.height
        mono_output.width = message.width
        mono_output.encoding = 'mono8'
        mono_output.is_bigendian = 0
        mono_output.step = message.width
        mono_output.data = gray.tobytes()
        self.mono_publisher.publish(mono_output)

        output = Image()
        output.header = message.header
        output.height = message.height
        output.width = message.width
        output.encoding = 'rgb8'
        output.is_bigendian = 0
        output.step = message.width * 3
        output.data = colors.tobytes()
        self.publisher.publish(output)

    @staticmethod
    def _turbo_like(normalized):
        """Interpolate a compact blue-to-red depth palette."""
        palette = np.array([
            [0, 0, 128],
            [0, 128, 255],
            [0, 220, 180],
            [255, 255, 0],
            [255, 80, 0],
            [180, 0, 0],
        ], dtype=np.float32)
        scaled = normalized * (len(palette) - 1)
        lower = np.floor(scaled).astype(np.int32)
        upper = np.minimum(lower + 1, len(palette) - 1)
        fraction = (scaled - lower)[..., None]
        return np.rint(
            palette[lower] * (1.0 - fraction) + palette[upper] * fraction
        ).astype(np.uint8)


def main(args=None):
    rclpy.init(args=args)
    node = DepthColorizer()
    try:
        rclpy.spin(node)
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
