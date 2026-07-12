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

#include "apriltag3_ros/detector_node.hpp"

#include <chrono>
#include <functional>

namespace apriltag3_ros
{

using namespace std::chrono_literals;

DetectorNode::DetectorNode(const rclcpp::NodeOptions & options)
: rclcpp::Node("apriltag3_detector", options)
{
  RCLCPP_INFO(this->get_logger(), "apriltag3_ros detector node started");

  timer_ = this->create_wall_timer(
    1s, std::bind(&DetectorNode::on_timer, this));
}

void DetectorNode::on_timer()
{
  // TODO(open-feach): subscribe to an image stream and run AprilTag 3 detection.
  RCLCPP_DEBUG(this->get_logger(), "detector tick");
}

}  // namespace apriltag3_ros

#include "rclcpp_components/register_node_macro.hpp"

RCLCPP_COMPONENTS_REGISTER_NODE(apriltag3_ros::DetectorNode)
