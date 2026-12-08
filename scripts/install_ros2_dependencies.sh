#!/usr/bin/env bash
# ==============================================================================
# ROS 2 Robotics Learning Lab — Dependency & ROS 2 Installation Script
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# Safe, non-destructive installer and validator for Ubuntu 22.04 / ROS 2 Humble.
# ==============================================================================
set -euo pipefail

CHECK_ONLY=0
if [ "${1:-}" = "--check" ]; then
    CHECK_ONLY=1
fi

if [ "$CHECK_ONLY" -eq 0 ]; then
    echo "============================================================"
    echo "ROS 2 Robotics Learning Lab — Environment & Dependency Check"
    echo "Author: Rahul Ramasamy"
    echo "============================================================"
fi

# 1. Detect Ubuntu Release
if [ ! -f /etc/os-release ]; then
    echo "[ERROR] Cannot detect operating system. /etc/os-release is missing."
    exit 1
fi

source /etc/os-release
echo "Detected OS: $NAME ($VERSION_ID, $VERSION_CODENAME)"

if [ "$VERSION_ID" != "22.04" ]; then
    echo "[WARNING] This script is optimized for Ubuntu 22.04 LTS (Jammy Jellyfish)."
    echo "Current version is $VERSION_ID ($VERSION_CODENAME)."
    if [ "$VERSION_ID" != "24.04" ]; then
        echo "[ERROR] Unsupported Ubuntu release. Please run on Ubuntu 22.04 LTS."
        exit 1
    fi
fi

# 2. Check existing ROS 2 installation
TARGET_DISTRO="humble"
if [ -f "/opt/ros/${TARGET_DISTRO}/setup.bash" ]; then
    [ "$CHECK_ONLY" -eq 0 ] && echo "[OK] ROS 2 ${TARGET_DISTRO} is already installed at /opt/ros/${TARGET_DISTRO}."
else
    if [ "$CHECK_ONLY" -eq 1 ]; then
        echo "[MISSING] ROS 2 ${TARGET_DISTRO} (/opt/ros/${TARGET_DISTRO}/setup.bash)"
        exit 1
    fi
    echo "[INFO] ROS 2 ${TARGET_DISTRO} was not found on this system."
    echo "To install ROS 2 ${TARGET_DISTRO} on Ubuntu 22.04, the following official steps are required:"
    echo "  1. Set locale to en_US.UTF-8"
    echo "  2. Add official Open Robotics GPG key"
    echo "  3. Add ROS 2 apt repository to /etc/apt/sources.list.d/ros2.list"
    echo "  4. Run 'sudo apt update && sudo apt install -y ros-humble-desktop'"
    echo ""
    read -p "Would you like to proceed with system-level package installation? (y/N): " -r CONFIRM
    if [[ ! "$CONFIRM" =~ ^[Yy]$ ]]; then
        echo "Installation aborted by user. No system files were modified."
        exit 0
    fi

    echo "Installing ROS 2 ${TARGET_DISTRO} (requires sudo)..."
    sudo apt update && sudo apt install -y software-properties-common curl gnupg lsb-release
    sudo add-apt-repository universe -y
    sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(source /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null
    sudo apt update
    sudo apt install -y ros-humble-desktop python3-colcon-common-extensions python3-rosdep python3-pytest
fi

# 3. Check and install development tools
echo ""
echo "Checking essential development tools..."
MISSING_TOOLS=()
if ! command -v colcon &>/dev/null; then
    MISSING_TOOLS+=("colcon")
fi
if ! command -v pytest &>/dev/null && ! command -v pytest-3 &>/dev/null && ! python3 -m pytest --version &>/dev/null; then
    MISSING_TOOLS+=("pytest")
fi
if ! command -v flake8 &>/dev/null && ! python3 -m flake8 --version &>/dev/null; then
    MISSING_TOOLS+=("flake8")
fi

run_apt_update() {
    if ! sudo apt update; then
        echo "[ERROR] 'sudo apt update' failed."
        echo "        If you see a 404 for 'packages.ros.org/ros/ubuntu' (an old ROS 1 repo),"
        echo "        remove or comment out that ROS 1 entry in /etc/apt/sources.list* and re-run."
        exit 1
    fi
}

if [ ${#MISSING_TOOLS[@]} -ne 0 ]; then
    echo "Missing tools: ${MISSING_TOOLS[*]}"
    if [ "$CHECK_ONLY" -eq 1 ]; then
        exit 1
    fi
    echo "Installing missing development tools via apt..."
    run_apt_update
    sudo apt install -y python3-colcon-common-extensions python3-pytest python3-flake8
else
    [ "$CHECK_ONLY" -eq 0 ] && echo "[OK] All essential tools (colcon, pytest, flake8) are present."
fi

# 4. Check and install required ROS 2 Humble workspace packages (zero ROS 1 packages)
[ "$CHECK_ONLY" -eq 0 ] && echo "" && echo "Checking required ROS 2 Humble workspace packages..."
REQUIRED_ROS_PACKAGES=(
    "ros-humble-ament-cmake"
    "ros-humble-ament-cmake-python"
    "ros-humble-ament-index-python"
    "ros-humble-rclcpp"
    "ros-humble-rclpy"
    "ros-humble-rcl-interfaces"
    "ros-humble-std-msgs"
    "ros-humble-geometry-msgs"
    "ros-humble-example-interfaces"
    "ros-humble-action-msgs"
    "ros-humble-rclcpp-action"
    "ros-humble-lifecycle-msgs"
    "ros-humble-rclcpp-lifecycle"
    "ros-humble-rosidl-default-generators"
    "ros-humble-rosidl-default-runtime"
    "ros-humble-launch"
    "ros-humble-launch-ros"
    "ros-humble-ros2launch"
    "ros-humble-ros2cli-common-extensions"
    "ros-humble-tf2"
    "ros-humble-tf2-ros"
    "ros-humble-tf2-tools"
    "ros-humble-tf2-geometry-msgs"
    "ros-humble-robot-state-publisher"
    "ros-humble-joint-state-publisher"
    "ros-humble-joint-state-publisher-gui"
    "ros-humble-rviz2"
    "ros-humble-urdfdom"
    "graphviz"
)
MISSING_ROS_PKGS=()
for pkg in "${REQUIRED_ROS_PACKAGES[@]}"; do
    if dpkg -s "$pkg" &>/dev/null; then
        [ "$CHECK_ONLY" -eq 0 ] && echo "  [OK] $pkg is installed"
    else
        echo "  [MISSING] $pkg"
        MISSING_ROS_PKGS+=("$pkg")
    fi
done

if [ ${#MISSING_ROS_PKGS[@]} -ne 0 ]; then
    if [ "$CHECK_ONLY" -eq 1 ]; then
        exit 1
    fi
    echo ""
    echo "Installing missing ROS 2 packages: ${MISSING_ROS_PKGS[*]}"
    run_apt_update
    sudo apt install -y "${MISSING_ROS_PKGS[@]}"
fi

if [ "$CHECK_ONLY" -eq 1 ]; then
    exit 0
fi

WS_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
echo ""
echo "============================================================"
echo "Dependency verification complete! Environment is ready."
echo "Workspace: $WS_DIR"
echo "To build packages, run: ./scripts/build_all.sh"
echo "============================================================"
