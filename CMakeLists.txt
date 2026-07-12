cmake_minimum_required(VERSION 3.20)
project(apriltag3_ros)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)

# --- Detector component -----------------------------------------------------
add_library(detector_component SHARED
  src/detector_node.cpp)

target_include_directories(detector_component PUBLIC
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
  "$<INSTALL_INTERFACE:include>")

target_compile_features(detector_component PUBLIC cxx_std_17)

target_link_libraries(detector_component PUBLIC
  rclcpp::rclcpp
  rclcpp_components::component)

# Registers the plugin and generates a standalone `detector_node` executable.
rclcpp_components_register_node(detector_component
  PLUGIN "apriltag3_ros::DetectorNode"
  EXECUTABLE detector_node)

# --- Install ----------------------------------------------------------------
install(TARGETS detector_component
  EXPORT export_${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin)

install(DIRECTORY include/
  DESTINATION include)

ament_export_targets(export_${PROJECT_NAME} HAS_LIBRARY_TARGET)
ament_export_dependencies(rclcpp rclcpp_components)

# --- Test -------------------------------------------------------------------
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
