# Configuration Guide

> 한국어: [CONFIGURATION_GUIDE.ko.md](CONFIGURATION_GUIDE.ko.md)

Full parameter reference for the `apriltag3_ros::AprilTagDetector` node. For a
quick overview and usage, see the [README](../README.md); this document is the
detailed companion.

Parameters are declared with
[`generate_parameter_library`](https://github.com/PickNikRobotics/generate_parameter_library)
from [`apriltag3_ros/src/apriltag_detector_parameters.yaml`](../apriltag3_ros/src/apriltag_detector_parameters.yaml),
which is the authoritative source for defaults and validation. Set them through
the params YAML or launch arguments:

```bash
ros2 launch apriltag3_ros apriltag_detector.launch.py \
    params_file:=/abs/path/to/your.yaml
```

## Dynamic vs. read-only

Only three parameters can be changed at runtime with `ros2 param set`; they are
applied immediately via an on-set callback (no image required):

| Dynamic | `detection_rate` · `pose_method` · `decision_margin_min` · `tag_pose_rotation_rpy` |
|---------|----------------------------------------------------------|

Every other parameter is **read-only**: applied once at construction, and
`ros2 param set` is rejected. Changing them would require rebuilding the
detector, its tag families, the subscription, or the TF broadcaster — so set
them via YAML/launch instead.

---

## I/O

| Parameter | Type | Default | Description |
|---|---|---|---|
| `image_topic` | string | `image_rect` | Base topic for `image_transport`. Input must be **rectified**; the matching `camera_info` is auto-derived as its sibling (no separate parameter). Must be non-empty. |
| `image_transport` | string | `raw` | Transport plugin (`raw`, `compressed`, `theora`, …). Read once at startup by `TransportHints`. Must be non-empty. |

## Processing rate

| Parameter | Type | Default | Range | Description |
|---|---|---|---|---|
| `detection_rate` | double | `0.0` | ≥ 0 | **Dynamic.** Upper bound on detection frequency (Hz). The node subscribes to every image but runs detection/pose at most this often, always on the most recent frame; earlier frames are dropped. Effective rate = `min(camera_fps, detection_rate)`. Uses the node clock (respects `use_sim_time`). `0` = process every frame. |

## Detector tunables

Direct `apriltag_detector_t` fields, fixed at construction (read-only).

| Parameter | Type | Default | Range | Description |
|---|---|---|---|---|
| `nthreads` | int | `1` | ≥ 1 | Worker threads used by the detector. |
| `quad_decimate` | double | `2.0` | ≥ 1 | Decimate the image by this factor before quad detection. Higher = faster but may miss small/distant tags. Decoding still uses full resolution. |
| `quad_sigma` | double | `0.0` | — | Gaussian blur sigma (px) on the segmentation image. `~0.8` helps on noisy inputs. |
| `refine_edges` | bool | `true` | — | Snap quad edges to strong gradients. Ignored when `quad_decimate == 1`. |
| `decode_sharpening` | double | `0.25` | — | Sharpening applied to the decoded image; helps small tags. |

## Quad threshold (`qtp.*`)

Segmentation/quad-fitting thresholds, fixed at construction (read-only).

| Parameter | Type | Default | Range | Description |
|---|---|---|---|---|
| `qtp.min_cluster_pixels` | int | `5` | ≥ 1 | Reject quads with fewer than this many pixels. |
| `qtp.max_nmaxima` | int | `10` | ≥ 1 | Max corner candidates per pixel cluster. |
| `qtp.critical_rad` | double | `0.17453293` | ≥ 0 | Reject edge pairs whose angle is within this many radians of straight/180°. `0` disables. Default ≈ 10°. |
| `qtp.max_line_fit_mse` | double | `10.0` | ≥ 0 | Max MSE when fitting lines to contours. |
| `qtp.min_white_black_diff` | int | `5` | 0–255 | Minimum white-vs-black brightness gap. |
| `qtp.deglitch` | bool | `false` | — | Deglitch the thresholded image. Useful only on very noisy inputs; slows detection. |

## Family & quality filter

| Parameter | Type | Default | Range | Description |
|---|---|---|---|---|
| `max_hamming` | int | `0` | 0–2 | Max Hamming error bits corrected during decode. Library hard limit is 2; larger values explode memory and false-positive rates. Read-only. |
| `decision_margin_min` | double | `0.0` | ≥ 0 | **Dynamic.** Drop detections whose `decision_margin` is below this. Rejects low-quality decodes on small/distant tags. `0` disables. |

## Pose estimation

| Parameter | Type | Default | Description |
|---|---|---|---|
| `pose_method` | string | `orthogonal_iteration` | **Dynamic.** Tag→camera pose solver (see below). |

Solvers:

| Value | Backend | Notes |
|---|---|---|
| `orthogonal_iteration` | apriltag `estimate_tag_pose` | Lu/Hager/Mjolsness orthogonal iteration. Recommended default. |
| `homography` | apriltag `estimate_pose_for_tag_homography` | Single-shot from the homography decomposition. |
| `ippe_square` | `cv::SOLVEPNP_IPPE_SQUARE` | Analytical 4-point solver for planar square markers. |
| `iterative` | `cv::SOLVEPNP_ITERATIVE` | Levenberg–Marquardt PnP refinement. |

**`pose_error` semantics** depend on the solver:

- `ippe_square` / `iterative` — RMS reprojection error (pixels).
- `orthogonal_iteration` — object-space error (apriltag units).
- `homography` — `0` (the estimator returns no error).

**Covariance** (`pose.covariance`, 6×6 row-major `[x, y, z, rx, ry, rz]`) is
always populated: linearized from the corner-reprojection Jacobian as
`(JᵀJ)⁻¹` scaled by residual σ², with a `σ² ≥ 0.25 px²` floor to avoid
overconfidence. Gate downstream consumers on `pose_error` and covariance.

### Pose rotation offset

| Parameter | Type | Default | Description |
|---|---|---|---|
| `tag_pose_rotation_rpy` | double[3] | `[0, 0, 0]` | **Dynamic.** `[roll, pitch, yaw]` in **degrees**, applied to every tag pose in its own frame. |

AprilTag's pose convention places the tag z-axis pointing *into* the tag, which
often disagrees with an application's frame (e.g. AR expects z pointing *out*).
This parameter applies a fixed rotation to each detection's orientation, in the
tag's own frame, using the ROS ZYX (`yaw · pitch · roll`) convention:

```
R_out = R_tag · R_offset       # orientation only; translation is unchanged
```

The classic case — flip the z-axis to point out of the tag (matching the
[MathWorks AR AprilTag example](https://kr.mathworks.com/help/vision/ug/augmented-reality-using-apriltag-markers.html)):

```yaml
tag_pose_rotation_rpy: [0.0, 180.0, 0.0]   # 180° about y
```

`[0, 0, 0]` (default) leaves poses untouched. Only orientation is rotated;
`position`, `pose_error`, and `covariance` are unaffected.

## TF broadcasting

Read-only; the broadcaster is created (or not) once at construction.

| Parameter | Type | Default | Description |
|---|---|---|---|
| `publish_tf` | bool | `true` | Broadcast a TF per detection (parent = image `header.frame_id`, child = `<tag_frame_prefix><id>`). Skipped for a detection whose pose solve failed. |
| `tag_frame_prefix` | string | `tag_` | Global default TF child-frame prefix (e.g. `tag_5`). Used when a group sets no prefix of its own. |

## Tag groups

Tag groups are the core organizing unit: named buckets that each declare their
own family, ID range, physical size, and TF prefix, so **one detector serves
multiple roles at once**. This avoids the usual one-family/one-size-per-detector
limit — docking markers, navigation landmarks, and object IDs commonly differ in
family, physical size, and downstream consumer.

Activate a group by listing its name in `tag_groups` and adding a matching block.
All fields are read-only (resolved into the detector's family table at
construction).

| Field | Type | Default | Range | Description |
|---|---|---|---|---|
| `family` | string | `tag36h11` | see below | Tag family for the group. |
| `id_begin` | int | `0` | ≥ 0 | First tag ID (inclusive). |
| `id_end` | int | `0` | ≥ 0 | Last tag ID (inclusive). Must be ≥ `id_begin`. |
| `size` | double | `0.05` | > 0 | Physical side length (m) of every tag in the group. Pose accuracy depends on this matching reality. |
| `tag_frame_prefix` | string | `""` | — | Per-group TF prefix. Empty → fall back to the global `tag_frame_prefix`. |

Supported `family` values: `tag16h5`, `tag25h9`, `tag36h10`, `tag36h11`,
`tagCircle21h7`, `tagCircle49h12`, `tagCustom48h12`, `tagStandard41h12`,
`tagStandard52h13`.

**Behavior**

- **Mix families & sizes.** Each declared family is loaded exactly once; every
  decoded tag is dispatched back to its group by `(family, ID)`.
- **Shared families.** Two groups may share a `family` as long as their ID ranges
  do not overlap.
- **Per-group TF namespaces.** Each group can publish under its own prefix
  (e.g. `tag_*` vs `dock_*`).
- **Allowlist semantics.** A tag whose family/ID falls outside every declared
  group is silently dropped — stray fiducials never pollute your topic.
- **Routing.** Every published `AprilTagDetection` carries the matched `group`
  and resolved `tf_frame_id`, so downstream nodes filter by role without
  hard-coding ID ranges.

### Worked example — landmarks + dock markers

10 cm `tag36h11` navigation landmarks and 5 cm `tag25h9` dock markers, seen by
the same camera, cleanly separated in TF, in the detection topic, and to
downstream consumers — without running two detectors.

```yaml
apriltag_detector:
  ros__parameters:
    publish_tf: true
    tag_frame_prefix: "tag_"            # global default (used by 'landmarks')
    tag_groups: ["landmarks", "dock"]

    landmarks:
      family: tag36h11
      id_begin: 0
      id_end: 99
      size: 0.10                        # 10 cm wall markers
      # tag_frame_prefix omitted -> uses the global "tag_"
      # TF: tag_0 … tag_99   |   detection.group="landmarks", tf_frame_id="tag_<id>"

    dock:
      family: tag25h9
      id_begin: 100
      id_end: 149
      size: 0.05                        # 5 cm dock fiducials
      tag_frame_prefix: "dock_"
      # TF: dock_100 … dock_149   |   detection.group="dock", tf_frame_id="dock_<id>"
```

With this config the navigation stack listens only for `tag_*` frames, the
docking controller filters `detections` on `group == "dock"` and looks up
`tf_frame_id` directly, and a stray `tag36h11` ID outside `0..99` is dropped.
