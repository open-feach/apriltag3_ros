# Array of AprilTag detections from a single image frame.
# header.stamp matches the image frame's timestamp.
# header.frame_id is the camera optical frame (or the configured override).
std_msgs/Header header
AprilTagDetection[] detections
