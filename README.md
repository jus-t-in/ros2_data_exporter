## 概述

ROS2 Data Exporter 是一个功能强大的 ROS 2 (Humble Hawksbill) C++ 包，旨在将 ROS 2 bag 文件（rosbag2）导出为多种格式，包括图像、点云数据（PCD）文件、IMU 数据和 GPS 数据。该工具便于从 bag 文件中提取和转换数据，以便在 ROS 生态系统外部进行分析、可视化和处理。新增了对MarkerArray类数据的处理，原项目在https://github.com/Geekgineer/ros2_bag_exporter

### 特性

#### 支持多种消息类型：

* **PointCloud2**: 将点云数据导出为 PCD 文件。
* **Image**: 将图像消息转换为 PNG 格式。
* **CompressedImage**: 将图像消息转换为 JPG 或 PNG 格式。
* **IR Image**: 将红外图像消息转换为 PNG 格式。
* **DepthImage**: 导出深度图像并使用适当的编码。
* **LaserScan**: 导出激光扫描数据。
* **IMU**: 导出 IMU 数据进行惯性测量分析。
* **GPS**: 导出 GPS 坐标和数据。
* **Path**: 将路径消息类型导出为 CSV 文件（包含时间戳、位置、方向等信息）。
* **Odometry**: 将里程计消息类型导出为 CSV 文件（包括时间戳、位置、速度等信息）。
* **MarkerArray**: 将可视化标记导出为两个 CSV 文件：

  * `objects_*.csv`: 每个标记/目标一行，包含完整的对象信息（ID、位置、缩放、颜色等）。
  * `points_*.csv`: 每个点一行，包含 3D 坐标和颜色，并通过 marker_id 与标记关联。

#### 可配置的导出设置：

* 通过 YAML 配置文件定义输入的 bag 文件、输出目录和存储格式。

#### 强大的错误处理：

* 提供全面的日志记录，方便调试。
* 在关键错误时优雅地关闭程序。

#### 自动目录管理：

* 根据配置自动为每个主题创建必要的目录。

## 安装

### 依赖项

确保系统安装了以下依赖项：

* ROS 2 Humble Hawksbill
* C++17 编译器
* YAML-CPP
* OpenCV
* PCL（点云库）
* CV Bridge
* rosbag2_cpp
* ament_index_cpp

### 安装依赖项

你可以使用 apt 安装必要的依赖项：

```bash
sudo apt update
sudo apt install -y ros-humble-rclcpp ros-humble-rosbag2-cpp ros-humble-rosbag2-storage libyaml-cpp-dev libopencv-dev ros-humble-cv-bridge ros-humble-sensor-msgs ros-humble-pcl-conversions ros-humble-pcl-ros libpcl-dev ros-humble-ament-index-cpp ros-humble-nav-msgs ros-humble-visualization-msgs
```

*注：如果使用不同版本的 ROS 2，请替换其中的 'humble'。*

### 安装过程

#### 1. 克隆仓库

进入你的 ROS 2 工作空间的 `src` 目录，并克隆 `ros2_bag_exporter` 仓库：

```bash
cd ~/ros2_ws/src
git clone https://github.com/Geekgineer/ros2_bag_exporter.git
```

请使用实际的仓库 URL。

#### 2. 构建包

返回工作空间根目录，并使用 `colcon` 构建包：

```bash
cd ~/ros2_ws
source opt/ros/humble/setup.bash
colcon build --packages-select ros2_bag_exporter
```

#### 3. 源化工作空间

构建成功后，源化工作空间以加载新包：

```bash
source ~/ros2_ws/install/setup.bash
```

*提示：为了自动源化工作空间，可以将上述命令添加到 shell 初始化文件（例如 `~/.bashrc`）中。*

## 配置

`ros2_bag_exporter` 的行为由 YAML 配置文件控制。默认情况下，配置文件位于包的共享目录下的 `config/exporter_config.yaml`。

### 配置文件结构

```yaml
bag_path: "/absolute/path/to/your/bagfile"
output_dir: "/absolute/path/to/output/directory"
storage_id: "sqlite3"  # 存储格式，确保与 bag 的存储格式匹配
topics:
  - name: "/camera/depth/image_raw"
    type: "DepthImage"
    encoding: "bgr8"    # 选项： "bgr8"（默认，彩色），"rgb"（彩色），"mono8"/"8UC1"（灰度），"16UC1"（原始深度）
    sample_interval: 10  # 每 10 条消息写入一个样本
  - name: "/camera/color/image_raw"
    type: "Image"
    encoding: "rgb8"     # 选项： "rgb8"（默认），"bgr8"，"mono8"，"mono16"
    sample_interval: 5   # 每 5 条消息写入一个样本
  - name: "/camera/color/image_raw/compressed"
    type: "CompressedImage"
    sample_interval: 5   # 每 5 条消息写入一个样本
  - name: "/imu_topic"
    type: "IMU"
    sample_interval: 100  # 每 100 条消息写入一个样本
  - name: "/gps_topic"
    type: "GPS"
    sample_interval: 100  # 每 100 条消息写入一个样本
  - name: "/lidar/points"
    type: "PointCloud2"
    sample_interval: 10   # 每 10 条消息写入一个样本
    save_mode: "auto"    # 可选： "intensity"、"rgb"、"rgba" 或 "auto"（默认：auto）
  - name: "/path"
    type: "Path"
    sample_interval: 1    # 每条消息写入一个样本
  - name: "/odom"
    type: "Odometry"
    sample_interval: 1    # 每条消息写入一个样本
  - name: "/synced/radar_markers"
    type: "MarkerArray"
    sample_interval: 1    # 每条消息写入一个样本
```

### 参数描述

* **bag_path**: 要导出的 ROS 2 bag 文件的绝对路径。
* **output_dir**: 导出文件保存的绝对路径。
* **storage_id**: 指定 bag 文件的存储格式。常见值包括：

  * `"sqlite3"`: ROS 2 bag 的默认存储格式。
  * `"mcap"`: 用于 MCAP 存储格式。
* **topics**: 要导出的主题列表。每个主题需要：

  * **name**: ROS 2 主题名称。
  * **type**: 消息类型（PointCloud2、Image、DepthImage、IMU、GPS 等）。
  * **encoding**（对于图像和深度图像）：

    * 对于图像：

      * `"rgb8"`：RGB 彩色（默认）
      * `"bgr8"`：BGR 彩色
      * `"mono8"`：8 位灰度
      * `"mono16"`：16 位灰度
    * 对于深度图像（支持可视化选项）：

      * `"bgr8"`：标准深度可视化（近处=蓝色，远处=红色）
      * `"rgb8"`：反转深度可视化（近处=红色，远处=蓝色）
      * `"16UC1"`：原始深度值（适合定量分析）
      * `"mono8"` 或 `"8UC1"`：灰度（暗=近，亮=远，标准约定）
        注：无效/零深度值在所有可视化模式中显示为黑色。
  * **sample_interval**: 消息写入的间隔（例如，每 100 条消息写入一个样本）。
  * **save_mode**（仅限 PointCloud2，选项）：

    * `"intensity"`：保存包含强度字段的 PCD（如果存在）。
    * `"rgb"`：保存包含 RGB 颜色的 PCD（如果存在）。
    * `"rgba"`：保存包含 RGBA 颜色的 PCD（如果存在）。
    * `"auto"`（默认）：优先保存强度，如果存在则保存 RGB、RGBA，最后保存 XYZ。

### MarkerArray 导出格式

导出 MarkerArray 主题时，每个消息帧生成**两个独立的 CSV 文件**：

#### 1. 对象文件：`objects_<timestamp>.csv`

包含每个标记的对象信息，每个标记一行：

* `marker_id`，`ns`（命名空间）
* `timestamp_sec`，`timestamp_nanosec`，`frame_id`
* `type`（0=箭头，1=立方体，2=球体，3=圆柱，4=LINE_STRIP，5=LINE_LIST，6=立方体列表，7=球体列表，8=点，9=TEXT_VIEW_FACING，10=MESH_RESOURCE，11=三角形列表）
* `action`（0=添加，1=修改，2=删除，3=删除所有）
* `pos_x`，`pos_y`，`pos_z`（位置）
* `orient_x`，`orient_y`，`orient_z`，`orient_w`（四元数方向）
* `scale_x`，`scale_y`，`scale_z`
* `color_r`，`color_g`，`color_b`，`color_a`（0-1 范围）
* `lifetime_sec`，`lifetime_nanosec`
* `frame_locked`，`num_points`，`num_colors`
* `mesh_resource`，`mesh_use_embedded_materials`，`text`

#### 2. 点云文件：`points_<timestamp>.csv`

包含每个点的点云数据，每个点一行：

* `marker_id`，`marker_ns`（将点与其父标记关联）
* `point_index`（标记内的点索引）
* `x`，`y`，`z`（3D 坐标）
* `color_r`，`color_g`，`color_b`，`color_a`（每个点的颜色，如果没有则使用标记颜色）

这种双文件结构便于分析标记级别和点级别的数据，并通过 `marker_id` 轻松进行关联。

## 使用方法

构建并源化工作空间后，使用以下命令运行 `bag_exporter` 节点：

```bash
ros2 run ros2_bag_exporter bag_exporter
```

### 命令行参数

* `--ros-args -p config_file:=<path_to_config>`: 指定自定义的 YAML 配置文件路径。


