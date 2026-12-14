"""Shared initial pose and wheel clearance for the model's two launch files."""

import math
from pathlib import Path

import yaml


LEG_JOINTS = ('hip_roll', 'hip_pitch', 'knee_pitch')
CLEARANCE = 0.005  # metres
STARTUP_STEPS = 200


def _number(section, key, name):
    if not isinstance(section, dict) or key not in section:
        raise ValueError(f'{name}.{key} is required')
    value = section[key]
    if type(value) not in (int, float) or not math.isfinite(value):
        raise ValueError(f'{name}.{key} must be a finite number')
    return value


def _load_mapping(path, key):
    data = yaml.safe_load(Path(path).read_text(encoding='utf-8'))
    if not isinstance(data, dict) or not isinstance(data.get(key), dict):
        raise ValueError(f'{path} must define a {key} mapping')
    return data


def load_physical_params(params_file, limits_file):
    """Reject targets the publishers or the Gazebo controller cannot reproduce."""
    params = _load_mapping(params_file, 'initial_pose')
    pose = params['initial_pose']
    limits = _load_mapping(limits_file, 'joint_limits')['joint_limits']
    for joint in LEG_JOINTS:
        target = _number(pose, joint, 'initial_pose')
        bounds = limits.get(joint, {})
        lower = _number(bounds, 'lower', f'joint_limits.{joint}')
        upper = _number(bounds, 'upper', f'joint_limits.{joint}')
        if not lower <= target <= upper:
            raise ValueError(f'initial_pose.{joint} must be within [{lower}, {upper}] rad')
    if _number(pose, 'wheel', 'initial_pose') != 0.0:
        raise ValueError('initial_pose.wheel must remain 0.0 because Gazebo leaves wheels free')
    return params


def load_model(xacro_file, params_file, limits_file, **xacro_args):
    """Resolve the same config files for Python and Xacro, including relative paths."""
    import xacro

    params_file = str(Path(params_file).resolve())
    limits_file = str(Path(limits_file).resolve())
    params = load_physical_params(params_file, limits_file)
    description = xacro.process_file(
        str(xacro_file),
        mappings={'params_file': params_file, 'limits_file': limits_file, **xacro_args},
    )
    return params, description.toxml()


def joint_state_zeros(params):
    """Map the four shared angles to joint_state_publisher's eight zeros."""
    return {
        f'{side}_{joint}_joint': float(params['initial_pose'][joint])
        for side in ('left', 'right')
        for joint in (*LEG_JOINTS, 'wheel')
    }


def minimum_wheel_bottom_height(params):
    """Sample the lower wheel surface relative to base_link from zero to target."""
    leg = params.get('leg')
    wheel = params.get('wheel')
    if not isinstance(leg, dict) or not isinstance(wheel, dict):
        raise ValueError('Physical parameters must define leg and wheel mappings')
    hip_z = _number(leg, 'hip_z_offset', 'leg')
    for section, name, keys in (
        (leg, 'leg', ('hip_link_length', 'thigh_length', 'calf_length')),
        (wheel, 'wheel', ('radius', 'width')),
    ):
        for key in keys:
            if _number(section, key, name) <= 0:
                raise ValueError(f'{name}.{key} must be positive')

    pose = params['initial_pose']
    lowest = math.inf
    for step in range(STARTUP_STEPS + 1):
        fraction = step / STARTUP_STEPS
        roll = pose['hip_roll'] * fraction
        pitch = pose['hip_pitch'] * fraction
        knee = pose['knee_pitch'] * fraction
        leg_drop = (
            leg['thigh_length'] * math.cos(pitch)
            + leg['calf_length'] * math.cos(pitch + knee)
        ) * math.cos(roll)
        # The hip offset has opposite signs on the two legs. Take the lower
        # side and include the vertical extent of the tilted wheel cylinder.
        side_drop = (leg['hip_link_length'] + wheel['width'] / 2) * abs(math.sin(roll))
        bottom = hip_z - leg_drop - side_drop - wheel['radius'] * abs(math.cos(roll))
        lowest = min(lowest, bottom)
    return lowest


def calculate_spawn_height(params):
    """Place the lowest sampled wheel surface above the ground plane."""
    return CLEARANCE - minimum_wheel_bottom_height(params)
