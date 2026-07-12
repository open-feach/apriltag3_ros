# apriltag3_ros

![ROS 2](https://img.shields.io/badge/ROS_2-Rolling_·_Jazzy_·_Lyrical-22314E?logo=ros&logoColor=white)
![License](https://img.shields.io/badge/license-Apache_2.0-blue)

[AprilTag 3](https://github.com/AprilRobotics/apriltag) 검출기를 위한 ROS 2 래퍼입니다. 정류(rectified)된 이미지 스트림에서 태그를 검출하고, 공분산과 함께 6-DoF 포즈를 추정하며, 선택적으로 TF를 브로드캐스트합니다 — **태그 그룹**을 지원해 검출기 하나로 여러 family·크기·역할을 동시에 처리합니다.

컴포저블 노드(`apriltag3_ros::AprilTagDetector`) 또는 독립 실행파일(`apriltag_detector`)로 동작합니다.

> English: [README.md](README.md)

## 기능

- **태그 그룹** — family, ID 범위, 물리 크기, TF 접두사를 각자 갖는 명명된 버킷. 한 카메라에서 `tag36h11` 랜드마크와 `tag25h9` 도킹 마커를 함께 처리.
- **6-DoF 포즈 + 공분산** — 여러 솔버 지원, 코너 재투영으로 선형화된 공분산.
- **의미 기반 라우팅** — 모든 검출이 `group`과 해석된 `tf_frame_id`를 포함하며, 선언되지 않은 태그는 버려집니다.
- **런타임 조정** — 검출 주기·포즈 방식·decision margin을 실행 중 재설정.

## 설치

ROS 2 **Rolling**, **Jazzy**, **Lyrical**을 지원합니다. 이 저장소는 `apriltag3_ros`와 메시지 패키지 `apriltag3_msgs`를 함께 담은 모노레포입니다.

```bash
cd ~/ros2_ws/src
git clone https://github.com/open-feach/apriltag3_ros.git
cd ~/ros2_ws
rosdep install --from-paths src --ignore-src -r -y
colcon build --packages-up-to apriltag3_ros
source install/setup.bash
```

## 사용법

```bash
ros2 launch apriltag3_ros apriltag_detector.launch.py \
    image_topic:=/camera/image_rect \
    params_file:=/abs/path/to/your.yaml
```

입력은 반드시 **정류된 이미지**여야 합니다 — 노드는 `CameraInfo.P`를 사용하며 왜곡을 0으로 가정합니다. 드라이버가 정류 스트림을 발행하지 않으면 상단에 `image_proc/rectify_node`를 연결하세요.

| 런치 인자 | 기본값 | 설명 |
|---|---|---|
| `params_file` | 내장 `config/apriltag_detector.yaml` | 파라미터 YAML (절대 경로). |
| `image_topic` | `image_rect` | 입력 이미지 토픽; `camera_info`는 그 형제 토픽. |
| `container_name` | `apriltag_container` | 컴포저블 노드 컨테이너. |
| `use_intra_process` | `true` | 컨테이너 내 intra-process 통신. |

## 토픽

| | 토픽 | 타입 |
|---|---|---|
| sub | `image_rect` | `sensor_msgs/Image` |
| sub | `camera_info` | `sensor_msgs/CameraInfo` |
| pub | `detections` | `apriltag3_msgs/AprilTagDetectionArray` |
| pub | `/tf` | `tf2_msgs/TFMessage` (`publish_tf`일 때) |

포즈는 카메라 광학 프레임(`image.header.frame_id`) 기준이며, TF 자식 프레임은 `<접두사><id>`입니다.

## 설정

파라미터는 `generate_parameter_library`로 선언됩니다. 모든 파라미터의 타입·기본값·검증·튜닝 설명은 **[설정 가이드](docs/CONFIGURATION_GUIDE.ko.md)**를 참조하세요. 주요 항목:

- **검출기** — `quad_decimate`, `quad_sigma`, `decode_sharpening`, `nthreads`, `decision_margin_min`.
- **포즈** — `pose_method`: `orthogonal_iteration`(기본), `homography`, `ippe_square`, `iterative`; `tag_pose_rotation_rpy`로 모든 태그 포즈에 고정 `[roll, pitch, yaw]`(도) 오프셋 적용(예: `[0, 180, 0]`은 z축을 태그 바깥으로 뒤집음).
- **TF** — `publish_tf`, `tag_frame_prefix`.

런타임 재설정이 가능한 것은 `detection_rate`, `pose_method`, `decision_margin_min`, `tag_pose_rotation_rpy` 뿐이며, 나머지는 읽기 전용(YAML·런치 인자로 설정)입니다.

### 태그 그룹

`tag_groups`의 각 이름은 동일한 이름의 블록이 있어야 합니다. 어떤 그룹의 family/ID 범위에도 속하지 않는 태그는 버려집니다.

| 필드 | 기본값 | 설명 |
|---|---|---|
| `family` | `tag36h11` | 태그 family (지원 9종 중 하나). |
| `id_begin` / `id_end` | `0` / `0` | 포함 ID 범위. |
| `size` | `0.05` | 물리적 한 변 길이 (m). |
| `tag_frame_prefix` | `""` | TF 접두사; 비우면 전역 기본값 사용. |

```yaml
apriltag_detector:
  ros__parameters:
    tag_groups: ["landmarks", "dock"]
    landmarks:            # 10 cm 내비 마커 → tag_0, tag_1, …
      family: tag36h11
      id_begin: 0
      id_end: 99
      size: 0.10
    dock:                 # 5 cm 도킹 마커 → dock_100, …
      family: tag25h9
      id_begin: 100
      id_end: 149
      size: 0.05
      tag_frame_prefix: "dock_"
```

다운스트림 노드는 `group`으로 필터링하고 `tf_frame_id`를 그대로 사용합니다 — ID 범위를 하드코딩할 필요가 없습니다.

## 메시지

`apriltag3_msgs`가 정의하는 타입:

- **`AprilTagDetectionArray`** — `header` + `AprilTagDetection[] detections`.
- **`AprilTagDetection`** — `group`, `family`, `id`, `tf_frame_id`, `hamming`, `decision_margin`, `size`, `center`, `corners[4]`, `pose`(공분산 포함), `pose_error`.

포즈 솔버가 실패한 검출도 배열에 발행됩니다(해당 TF만 생략). 다운스트림에서는 `pose_error`와 공분산으로 게이팅하세요.

## 라이선스

[Apache-2.0](LICENSE)
