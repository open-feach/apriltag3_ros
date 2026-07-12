# A single AprilTag detection.

# Name of the tag group this detection belongs to (as configured in the
# detector's `tag_groups`). Useful for downstream consumers that route
# detections by semantic role (e.g. "primary", "dock") rather than by
# family/ID alone.
string group

# Tag family name (e.g. "tag36h11", "tagStandard41h12").
string family

# Numeric ID of the detected tag within its family.
int32 id

# Resolved TF child frame id used when broadcasting this detection's TF
# (i.e. `<tag_frame_prefix><id>`, with the group's per-group prefix
# applied if set, otherwise the global default). Populated regardless of
# whether `publish_tf` is enabled, so consumers can look up the tag in
# their own TF graph.
string tf_frame_id

# Hamming distance between detected code and matched code (0 = perfect match).
int32 hamming

# Detector decision margin. Higher = more confident detection.
float32 decision_margin

# Physical tag size in meters (edge length of the black border).
# 0 if unknown / not configured for this id.
float64 size

# Tag center in image pixel coordinates (z is unused, kept as 0).
geometry_msgs/Point center

# Tag corner points in image pixel coordinates (z is unused, kept as 0).
# Order follows the apriltag library convention (counter-clockwise starting
# from the bottom-left corner of the tag as printed).
geometry_msgs/Point[4] corners

# 6-DoF pose of the tag in the camera optical frame, plus 6x6 covariance
# (row-major: [x, y, z, rx, ry, rz]). Populated only when pose estimation
# is enabled and camera intrinsics are available.
geometry_msgs/PoseWithCovariance pose

# Reprojection error from the pose solver (pixels). 0 if pose not estimated.
float64 pose_error
