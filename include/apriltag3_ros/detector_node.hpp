// Copyright 2026 Open Feach Robotics
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef APRILTAG3_ROS__DETECTOR_NODE_HPP_
#define APRILTAG3_ROS__DETECTOR_NODE_HPP_

#include "rclcpp/rclcpp.hpp"

namespace apriltag3_ros
{

/// Skeleton AprilTag 3 detector node.
///
/// This is a build-ready template: it stands up as a composable component and
/// as a standalone `detector_node` executable, but performs no detection yet.
class DetectorNode : public rclcpp::Node
{
public:
  explicit DetectorNode(const rclcpp::NodeOptions & options);

private:
  void on_timer();

  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace apriltag3_ros

#endif  // APRILTAG3_ROS__DETECTOR_NODE_HPP_
