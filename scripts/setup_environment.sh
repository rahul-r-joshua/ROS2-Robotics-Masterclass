#!/usr/bin/env bash
# ==============================================================================
# Setup Environment for ROS 2 Robotics Learning Lab
# Sets up ROS 2 Humble environment variables and checks required tooling.
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# ==============================================================================

# Detect ROS 2 installation
ROS_DISTRO_TARGET="humble"
if [ -f "/opt/ros/${ROS_DISTRO_TARGET}/setup.bash" ]; then
    echo "Found ROS 2 ${ROS_DISTRO_TARGET} at /opt/ros/${ROS_DISTRO_TARGET}"
    source "/opt/ros/${ROS_DISTRO_TARGET}/setup.bash"
else
    echo "ERROR: /opt/ros/${ROS_DISTRO_TARGET}/setup.bash not found!"
    echo "Please ensure ROS 2 ${ROS_DISTRO_TARGET} is installed on Ubuntu 22.04 LTS."
    return 1 2>/dev/null || exit 1
fi

# Set safe local networking parameters to avoid multi-machine packet collisions in classrooms/labs
export ROS_DOMAIN_ID=0
if [ -n "${CYCLONEDDS_URI:-}" ] && [ "${RMW_IMPLEMENTATION:-}" = "rmw_cyclonedds_cpp" ]; then
    echo "[INFO] CYCLONEDDS_URI is set ($CYCLONEDDS_URI); keeping ROS_LOCALHOST_ONLY=${ROS_LOCALHOST_ONLY:-0} to avoid duplicate loopback selection."
else
    export ROS_LOCALHOST_ONLY=1
fi
export PYTHONUNBUFFERED=1

echo "------------------------------------------------------------"
echo "ROS 2 Environment Configured:"
echo "  ROS_DISTRO         : $ROS_DISTRO"
echo "  ROS_VERSION        : $ROS_VERSION"
echo "  ROS_DOMAIN_ID      : $ROS_DOMAIN_ID"
echo "  ROS_LOCALHOST_ONLY : $ROS_LOCALHOST_ONLY"
echo "------------------------------------------------------------"

# Verify tools
for tool in colcon ros2 pytest; do
    if which $tool >/dev/null 2>&1; then
        echo "  [OK] Tool found: $tool ($(which $tool))"
    else
        echo "  [WARNING] Tool missing: $tool"
    fi
done

echo ""
echo "Setup complete! Remember to build the workspace using:"
echo "  ./scripts/build_all.sh"
echo "And source the overlay using:"
echo "  source install/setup.bash"
