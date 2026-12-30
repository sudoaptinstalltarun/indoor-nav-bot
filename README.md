# indoor-nav-bot

An indoor autonomous navigation robot on **ROS 2 Jazzy** (Ubuntu 24.04): Gazebo simulation, SLAM with `slam_toolbox`, localization, and autonomous navigation with Nav2. The real robot runs on a Raspberry Pi with an ESP32 motor/encoder bridge.

Based on [joshnewans/articubot_one](https://github.com/joshnewans/articubot_one) (the `new_gazebo` branch: the Humble version with its simulation moved to new Gazebo) and ported to Jazzy. Credit to Josh Newans / Articulated Robotics for the original package and the [tutorial series](https://articulatedrobotics.xyz/tutorials/mobile-robot/project-overview).

---

## Branches

| Branch | Use it for |
|---|---|
| `main` | **Simulation** on a laptop or PC (Gazebo, SLAM, localization, Nav2) |
| `hardware` | **The real robot**: everything in `main`, plus the ESP32 firmware, the serial port config and the encoder settings |

```bash
git switch main        # simulation
git switch hardware    # real robot
```
Rebuild after every switch (see [Build](#3-build)).

---

## What changed from the original (Humble → Jazzy)

| File | Change | Why |
|---|---|---|
| `config/twist_mux.yaml` | `use_stamped: false` | twist_mux on Jazzy defaults to `TwistStamped`; teleop and Nav2 here send plain `Twist` |
| `launch/launch_robot.launch.py` | Added a `twist_stamper` node (`/diff_cont/cmd_vel_unstamped` → `/diff_cont/cmd_vel`) | The Jazzy `diff_drive_controller` only accepts `TwistStamped` |
| `config/mapper_params_online_async.yaml` | Mapping mode | Used to make a new map |
| `config/mapper_params_localization.yaml` | New: localization mode with a saved map | slam_toolbox localization |
| `config/nav2_params.yaml` | Replaced with the Jazzy default from `nav2_bringup` | The Humble file doesn't match Jazzy plugins |
| `config/my_controllers.yaml`, `description/robot_core.xacro` | Wheel radius 0.0325 m, separation 0.1785 m | Real robot geometry |
| `config/sim.rviz` | New RViz config | RobotModel and Map displays with Transient Local durability |
| `worlds/maze.world` | New maze world | Used for mapping and navigation tests |
| *(hardware)* `description/ros2_control.xacro` | ESP32 serial port by-path, `enc_counts_per_rev` 1556 | Real hardware |
| *(hardware)* `launch/rplidar.launch.py` | Lidar serial port by-path, `serial_baudrate` 115200 | Two CP2102 devices share the same serial number, so by-id names collide |
| *(hardware)* `firmware/` | ESP32 and Arduino ROSArduinoBridge firmware | Motor and encoder bridge |

---

## Hardware (on the `hardware` branch)

| Part | Model |
|---|---|
| Onboard computer | Raspberry Pi, Ubuntu 24.04 Server (aarch64), ROS 2 Jazzy `ros-base` |
| Motor/encoder bridge | ESP32 DevKit V1 (30-pin) over USB, 57600 baud (earlier: Arduino Nano) |
| Motor driver | Cytron MDD10A Rev 2.0 (sign-magnitude PWM/DIR) |
| Motors | Rhino GB37 12 V 330 RPM with quadrature encoders, 1556 counts per wheel revolution |
| Lidar | RPLidar (115200 baud) |

### ESP32 pin map
| Signal | ESP32 GPIO |
|---|---|
| Left motor PWM / DIR (MDD10A PWM1 / DIR1) | 25 / 26 |
| Right motor PWM / DIR (MDD10A PWM2 / DIR2) | 32 / 33 |
| Left encoder A / B | 18 / 19 |
| Right encoder A / B | 21 / 22 |
| Encoder power | **3.3 V** (keeps encoder outputs at ESP32-safe levels) |
| GND | ESP32 GND, MDD10A GND and encoder GND all connected together |

Firmware settings: 20 kHz PWM, 11-bit (0–2047), PID Kp 160, Kd 96, Ki 0, Ko 50, 30 Hz PID loop, 2 s auto-stop.

---

## 1. Install ROS 2 Jazzy (Ubuntu 24.04)

Skip this if Jazzy is already installed.
```bash
sudo apt update && sudo apt install -y software-properties-common curl
sudo add-apt-repository universe
sudo curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg
echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(. /etc/os-release && echo $UBUNTU_CODENAME) main" | sudo tee /etc/apt/sources.list.d/ros2.list > /dev/null
sudo apt update
sudo apt install -y ros-jazzy-desktop      # laptop
# sudo apt install -y ros-jazzy-ros-base   # Raspberry Pi
sudo apt install -y python3-colcon-common-extensions python3-rosdep git
sudo rosdep init
rosdep update
```

## 2. Install dependencies

**Laptop (simulation):**
```bash
sudo apt install -y \
  ros-jazzy-ros-gz ros-jazzy-gz-ros2-control \
  ros-jazzy-ros2-control ros-jazzy-ros2-controllers \
  ros-jazzy-xacro ros-jazzy-joint-state-publisher-gui \
  ros-jazzy-twist-mux ros-jazzy-twist-stamper \
  ros-jazzy-teleop-twist-keyboard \
  ros-jazzy-slam-toolbox \
  ros-jazzy-navigation2 ros-jazzy-nav2-bringup
```

**Raspberry Pi (real robot):**
```bash
sudo apt install -y \
  ros-jazzy-ros2-control ros-jazzy-ros2-controllers \
  ros-jazzy-xacro ros-jazzy-twist-mux ros-jazzy-twist-stamper \
  ros-jazzy-rplidar-ros libserial-dev
sudo usermod -aG dialout $USER      # serial port access; log out and back in afterwards
```

## 3. Build

**Laptop (simulation):**
```bash
mkdir -p ~/robot_ws/src && cd ~/robot_ws/src
git clone -b main https://github.com/sudoaptinstalltarun/indoor-nav-bot.git articubot_one
cd ~/robot_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build --symlink-install
source install/setup.bash
```

**Raspberry Pi (real robot):**
```bash
mkdir -p ~/robot_ws/src && cd ~/robot_ws/src
git clone -b hardware https://github.com/sudoaptinstalltarun/indoor-nav-bot.git articubot_one
git clone -b humble https://github.com/joshnewans/diffdrive_arduino.git
cd ~/robot_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build --symlink-install
source install/setup.bash
```
`diffdrive_arduino` (humble branch) builds on Jazzy with an `on_init` deprecation warning. That's only a warning and is safe to ignore.

Optional: source automatically in every new terminal.
```bash
echo "source /opt/ros/jazzy/setup.bash" >> ~/.bashrc
echo "source ~/robot_ws/install/setup.bash" >> ~/.bashrc
```

---

## 4. Simulation (`main` branch)

Run every command from `~/robot_ws`, each in its own terminal.

### 4.1 Start the sim
```bash
ros2 launch articubot_one launch_sim.launch.py
# with the maze world (check the argument name with: --show-args)
ros2 launch articubot_one launch_sim.launch.py world:=./src/articubot_one/worlds/maze.world
```

### 4.2 RViz
```bash
rviz2 -d src/articubot_one/config/sim.rviz --ros-args -p use_sim_time:=true
```
If you set up RViz by hand: on the RobotModel display, use Description Topic `/robot_description` with **Durability: Transient Local**. Without that, the robot doesn't appear.

### 4.3 Drive with the keyboard
```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```

### 4.4 Make a map (SLAM)
```bash
ros2 launch slam_toolbox online_async_launch.py use_sim_time:=true \
  slam_params_file:=./src/articubot_one/config/mapper_params_online_async.yaml
```
On Jazzy the argument is **`slam_params_file`**. If you pass `params_file`, it's silently ignored.

Drive around the whole area, then in RViz open **Panels → Add New Panel → SlamToolboxPlugin**:
- **Save Map** → `my_map_save` (creates `.pgm` + `.yaml`, used by AMCL)
- **Serialize Map** → `my_map_serial` (creates `.data` + `.posegraph`, used by slam_toolbox localization)

The files are saved in the folder slam_toolbox was started from. Stop SLAM before you localize.

### 4.5 Localization (choose one method)

**A. slam_toolbox localization.** Set `map_file_name` in `config/mapper_params_localization.yaml` to your serialized map's path, without the extension, then run:
```bash
ros2 launch slam_toolbox online_async_launch.py use_sim_time:=true \
  slam_params_file:=./src/articubot_one/config/mapper_params_localization.yaml
```

**B. AMCL**
```bash
ros2 launch nav2_bringup localization_launch.py map:=./my_map_save.yaml use_sim_time:=true
```
Then click **2D Pose Estimate** in RViz to set where the robot is. Set the Map display's durability to **Transient Local**.

### 4.6 Navigation (Nav2)
Run this alongside localization:
```bash
ros2 launch nav2_bringup navigation_launch.py use_sim_time:=true \
  params_file:=./src/articubot_one/config/nav2_params.yaml
```
Wait for "Managed nodes are active", then send a goal with **2D Goal Pose** in RViz. Don't run teleop at the same time, because both publish to `/cmd_vel`.

---

## 5. Real robot (`hardware` branch)

### 5.1 Flash the ESP32
1. Open `firmware/esp32/ROSArduinoBridge/ROSArduinoBridge.ino` in Arduino IDE. The folder name must stay `ROSArduinoBridge`.
2. Board: **ESP32 Dev Module**. Install the "esp32 by Espressif" board package first if you don't have it.
3. Upload. Then open the Serial Monitor at **57600 baud** with line ending **Carriage return**. Type `e` and you should get two encoder counts back, for example `0 0`.

The Arduino Nano/Uno version (used before the ESP32) is in `firmware/arduino/ROSArduinoBridge/`.

### 5.2 USB ports
The ESP32 and the RPLidar both use CP2102 USB chips with the same serial number, so the config uses **by-path** names. These are tied to the **physical USB socket**:
| Device | Pi USB socket | Path |
|---|---|---|
| ESP32 | port **1.2** (lower blue) | `/dev/serial/by-path/platform-fd500000.pcie-pci-0000:01:00.0-usb-0:1.2:1.0-port0` |
| Lidar | port **1.1** (upper blue) | `/dev/serial/by-path/platform-fd500000.pcie-pci-0000:01:00.0-usb-0:1.1:1.0-port0` |

Check where each device is with `ls -l /dev/serial/by-path/`. If a device shows up on a different port, move its plug to the correct socket, or update `description/ros2_control.xacro` / `launch/rplidar.launch.py`.

### 5.3 Network setup (laptop and Pi)
Add these to `~/.bashrc` on **both** machines:
```bash
export ROS_DOMAIN_ID=7
export ROS_AUTOMATIC_DISCOVERY_RANGE=SUBNET
```
Keep both clocks in sync:
```bash
sudo timedatectl set-ntp true
```

### 5.4 Run
**On the Pi**, over SSH:
```bash
ssh pi@<pi-ip>
ros2 launch articubot_one launch_robot.launch.py
```
**On the Pi**, in a second SSH session, start the lidar:
```bash
ros2 launch articubot_one rplidar.launch.py
```
**On the laptop:**
```bash
ros2 control list_controllers        # diff_cont and joint_broad should both say: active
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```
For the first run, put the robot on a stand with its wheels off the ground, and press `z` a few times in teleop to lower the speed.

SLAM, localization and Nav2 are tested in simulation only so far. On the real robot, run the same commands with `use_sim_time:=false`.

---

## Troubleshooting

| Problem | Cause → fix |
|---|---|
| Robot not visible in RViz | RobotModel durability must be **Transient Local**; Fixed Frame `odom` (or `map` once localization is running) |
| Map not visible in RViz | Map display durability must be **Transient Local** |
| `Frame [map] does not exist` | Localization isn't running, or the initial pose isn't set (**2D Pose Estimate**) |
| Sim robot doesn't move | Check `use_stamped: false` in `twist_mux.yaml` |
| Real robot doesn't move, controllers active | `twist_stamper` must be running: `ros2 node list \| grep twist_stamper` |
| `LibSerial::OpenFailed ... Bad file descriptor` | The ESP32 isn't at the configured by-path (wrong USB socket, or not detected): `ls -l /dev/serial/by-path/` |
| slam_toolbox ignores the config | Use `slam_params_file:=`, not `params_file:=` |
| Laptop and Pi can't see each other's topics | Same `ROS_DOMAIN_ID` and `ROS_AUTOMATIC_DISCOVERY_RANGE` on both; then run `ros2 daemon stop` |
| `No such file or directory` for a params file | Run from `~/robot_ws` (the paths start with `./src/...`) |

---

## Credits
- [articubot_one](https://github.com/joshnewans/articubot_one) and [diffdrive_arduino](https://github.com/joshnewans/diffdrive_arduino) by Josh Newans (Articulated Robotics)
- [ros_arduino_bridge](https://github.com/hbrobotics/ros_arduino_bridge) (ROSArduinoBridge firmware)
- Ported to ROS 2 Jazzy, with ESP32 support added, by Tarun Kumar ([@sudoaptinstalltarun](https://github.com/sudoaptinstalltarun))

articubot_one has no license file, but its README invites people to make their own copy. The ROSArduinoBridge firmware is BSD-licensed (see `firmware/LICENSE` on the `hardware` branch).
