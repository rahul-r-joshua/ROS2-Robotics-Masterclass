#!/usr/bin/env bash
# ==============================================================================
# Build all packages in ros2_basics_ws
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# ==============================================================================
set -e

WS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$WS_DIR"

echo "============================================================"
echo "Building ROS 2 packages in: $WS_DIR"
echo "============================================================"

# Auto-verify and install any missing ROS 2 Humble workspace dependencies
if ! bash "$WS_DIR/scripts/install_ros2_dependencies.sh" --check; then
    echo "Missing ROS 2 dependencies detected — installing automatically..."
    bash "$WS_DIR/scripts/install_ros2_dependencies.sh"
fi

# Source ROS 2 base installation
if [ -f "/opt/ros/humble/setup.bash" ]; then
    source /opt/ros/humble/setup.bash
else
    echo "Error: /opt/ros/humble/setup.bash not found."
    exit 1
fi

# Cap parallel C++ build jobs so low-RAM machines do not freeze
export CMAKE_BUILD_PARALLEL_LEVEL="${CMAKE_BUILD_PARALLEL_LEVEL:-2}"

# 1. Build interfaces first to guarantee code generation
echo "Building interface package first..."
colcon build --symlink-install --parallel-workers 2 --packages-select ros2_learning_interfaces

# 2. Source the new interfaces
source "$WS_DIR/install/setup.bash"

# 3. Build all remaining packages
echo "Building all packages..."
colcon build --symlink-install --parallel-workers 2

echo ""
echo "============================================================"
echo "Build finished successfully!"
echo "To source your newly built packages, run:"
echo "  source $WS_DIR/install/setup.bash"
echo "============================================================"
