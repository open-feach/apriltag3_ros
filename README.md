# apriltag3_ros

![ROS 2](https://img.shields.io/badge/ROS_2-Rolling_·_Jazzy_·_Lyrical-22314E?logo=ros&logoColor=white)
![License](https://img.shields.io/badge/license-Apache_2.0-blue)

ROS 2 wrapper for the [AprilTag 3](https://github.com/AprilRobotics/apriltag) detector. Detects tags in a rectified image stream, estimates 6-DoF pose with covariance, and optionally broadcasts TF — with **tag groups** so a single detector can serve multiple families, sizes, and semantic roles at once.

Runs as a composable node (`apriltag3_ros::AprilTagDetector`) or a standalone executable (`apriltag_detector`).

> 한국어 문서: [README.ko.md](README.ko.md)

## Features

- **Tag groups** — named buckets, each with its own family, ID range, physical size, and TF prefix. Mix `tag36h11` landmarks and `tag25h9` dock markers on one camera.
- **6-DoF pose + covariance** — several solvers; covariance linearized from corner reprojection.
- **Semantic routing** — every detection carries its `group` and resolved `tf_frame_id`; undeclared tags are dropped.
- **Runtime-tunable** — detection rate, pose method, and decision margin reconfigure live.

## Installation

Supports ROS 2 **Rolling**, **Jazzy**, and **Lyrical**. This is a monorepo containing both `apriltag3_ros` and its message package `apriltag3_msgs`.

```bash
cd ~/ros2_ws/src
git clone https://github.com/open-feach/apriltag3_ros.git
cd ~/ros2_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build --packages-up-to apriltag3_ros
source install/setup.bash
```

## Usage

```bash
ros2 launch apriltag3_ros apriltag_detector.launch.py \
    image_topic:=/camera/image_rect \
    params_file:=/abs/path/to/your.yaml
```

Input must be **rectified** — the node reads `CameraInfo.P` and assumes zero distortion. Pair with `image_proc/rectify_node` upstream if your driver does not publish a rectified stream.

| Launch arg | Default | Description |
|---|---|---|
| `params_file` | bundled `config/apriltag_detector.yaml` | Parameters YAML (absolute path). |
| `image_topic` | `image_rect` | Input image topic; `camera_info` is its sibling. |
| `container_name` | `apriltag_container` | Composable node container. |
| `use_intra_process` | `true` | Intra-process comms in the container. |

## Topics

| | Topic | Type |
|---|---|---|
| sub | `image_rect` | `sensor_msgs/Image` |
| sub | `camera_info` | `sensor_msgs/CameraInfo` |
| pub | `detections` | `apriltag3_msgs/AprilTagDetectionArray` |
| pub | `/tf` | `tf2_msgs/TFMessage` (when `publish_tf`) |

Poses are in the camera optical frame (`image.header.frame_id`); TF child frames are `<prefix><id>`.

## Configuration

Parameters are declared via `generate_parameter_library`. See the **[Configuration Guide](docs/CONFIGURATION_GUIDE.md)** for the full reference — every parameter with types, defaults, validation, and tuning notes. Highlights:

- **Detector** — `quad_decimate`, `quad_sigma`, `decode_sharpening`, `nthreads`, `decision_margin_min`.
- **Pose** — `pose_method`: `orthogonal_iteration` (default), `homography`, `ippe_square`, `iterative`; `tag_pose_rotation_rpy` applies a fixed `[roll, pitch, yaw]` (deg) offset to every tag pose (e.g. `[0, 180, 0]` flips z out of the tag).
- **TF** — `publish_tf`, `tag_frame_prefix`.

Only `detection_rate`, `pose_method`, `decision_margin_min`, and `tag_pose_rotation_rpy` are runtime-reconfigurable; the rest are read-only (set via YAML or launch args).

### Tag groups

Each name in `tag_groups` needs a matching block. Tags whose family/ID falls outside every group are dropped.

| Field | Default | Description |
|---|---|---|
| `family` | `tag36h11` | Tag family (one of the 9 supported). |
| `id_begin` / `id_end` | `0` / `0` | Inclusive ID range. |
| `size` | `0.05` | Physical edge length (m). |
| `tag_frame_prefix` | `""` | TF prefix; empty → global default. |

```yaml
apriltag_detector:
  ros__parameters:
    tag_groups: ["landmarks", "dock"]
    landmarks:            # 10 cm nav markers → tag_0, tag_1, …
      family: tag36h11
      id_begin: 0
      id_end: 99
      size: 0.10
    dock:                 # 5 cm dock markers → dock_100, …
      family: tag25h9
      id_begin: 100
      id_end: 149
      size: 0.05
      tag_frame_prefix: "dock_"
```

Downstream nodes filter by `group` and use `tf_frame_id` directly — no hard-coded ID ranges.

## Messages

`apriltag3_msgs` defines:

- **`AprilTagDetectionArray`** — `header` + `AprilTagDetection[] detections`.
- **`AprilTagDetection`** — `group`, `family`, `id`, `tf_frame_id`, `hamming`, `decision_margin`, `size`, `center`, `corners[4]`, `pose` (with covariance), `pose_error`.

Detections with a failed pose solve are still published (only their TF is skipped); gate downstream on `pose_error` and covariance.

## License

[Apache-2.0](LICENSE)
