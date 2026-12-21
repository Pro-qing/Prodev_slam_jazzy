# Scripts

> **English | [简体中文](readme_CN.md) | [Project README](../README.md)**

This directory contains commonly used project scripts.

## docker_run.sh

Script for quickly starting the Docker development container.

### Usage

~~~bash
bash scripts/docker_run.sh [options]
~~~

### Options

| Option | Description |
|------|------|
| `--build` | Force a Docker image rebuild |
| `--no-cache` | Rebuild without cache when the source changes. Implies `--build` |
| `--gui` | Enable GUI support through X11 forwarding and automatically mount the NVIDIA GPU (RTX 5070) |
| `--dev` | Mount local wheel-leg bringup, model, control, teleoperation UI, SLAM, and MID-360 source into the container |
| `--mirror <official\|ustc>` | Select the apt mirror. Defaults to `official`. Users in China may prefer `ustc` |
| `--wsl` | Adjust X11 and GPU options for Windows WSL2 |
| `--help` / `-h` | Show help |

### Examples

~~~bash
# Basic run
bash scripts/docker_run.sh

# Enable GUI (Gazebo / RViz2)
bash scripts/docker_run.sh --gui

# Development mode: mount local source and enable GUI
bash scripts/docker_run.sh --gui --dev

# Force a rebuild
bash scripts/docker_run.sh --build --gui

# Build with the USTC mirror
bash scripts/docker_run.sh --build --mirror ustc

# Rebuild without cache after source changes
bash scripts/docker_run.sh --no-cache --gui --mirror ustc

# Enable GUI under WSL2
bash scripts/docker_run.sh --gui --wsl

# Full development setup (build + GUI + mirror + source mounts)
bash scripts/docker_run.sh --build --gui --dev --mirror ustc
~~~

## Notes

- Before using `--gui`, make sure the host has the NVIDIA driver and NVIDIA Container Toolkit installed.
- If X11 forwarding fails, try running `xhost +local:docker` first.
- WSL2 users need to run an X Server such as VcXsrv or Xming on Windows and enable "Disable access control".
- Users in China may use `--mirror ustc` to speed up image builds.
