# 설정 가이드

> English: [CONFIGURATION_GUIDE.md](CONFIGURATION_GUIDE.md)

`apriltag3_ros::AprilTagDetector` 노드의 전체 파라미터 레퍼런스입니다. 개요와
사용법은 [README](../README.ko.md)를 참고하세요. 이 문서는 그 상세 보완판입니다.

파라미터는
[`generate_parameter_library`](https://github.com/PickNikRobotics/generate_parameter_library)로
[`apriltag3_ros/src/apriltag_detector_parameters.yaml`](../apriltag3_ros/src/apriltag_detector_parameters.yaml)에서
선언되며, 이 파일이 기본값과 검증 규칙의 기준입니다. 파라미터는 params YAML 또는
런치 인자로 설정합니다:

```bash
ros2 launch apriltag3_ros apriltag_detector.launch.py \
    params_file:=/abs/path/to/your.yaml
```

## 동적 vs 읽기 전용

`ros2 param set`으로 런타임 변경이 가능한 파라미터는 세 개뿐이며, on-set 콜백을
통해 즉시 적용됩니다(이미지 불필요):

| 동적 | `detection_rate` · `pose_method` · `decision_margin_min` · `tag_pose_rotation_rpy` |
|------|----------------------------------------------------------|

나머지는 모두 **읽기 전용**입니다: 생성 시 한 번 적용되고 `ros2 param set`은
거부됩니다. 이들을 바꾸려면 검출기·태그 family·구독·TF 브로드캐스터를 재생성해야
하므로 YAML/런치로만 설정합니다.

---

## I/O

| 파라미터 | 타입 | 기본값 | 설명 |
|---|---|---|---|
| `image_topic` | string | `image_rect` | `image_transport`의 기준 토픽. 입력은 반드시 **정류(rectified)** 이미지여야 하며, `camera_info`는 그 형제 토픽으로 자동 유도됩니다(별도 파라미터 없음). 비어 있으면 안 됨. |
| `image_transport` | string | `raw` | 전송 플러그인(`raw`, `compressed`, `theora`, …). 시작 시 `TransportHints`가 한 번 읽음. 비어 있으면 안 됨. |

## 처리율

| 파라미터 | 타입 | 기본값 | 범위 | 설명 |
|---|---|---|---|---|
| `detection_rate` | double | `0.0` | ≥ 0 | **동적.** 검출 주기 상한(Hz). 노드는 모든 이미지를 구독하되 검출/포즈는 이 빈도 이하로, 항상 가장 최근 프레임에 대해 실행합니다(먼저 도착한 프레임은 버림). 실효 주기 = `min(camera_fps, detection_rate)`. 노드 클럭 사용(`use_sim_time` 존중). `0` = 모든 프레임 처리. |

## 검출기 튜너블

`apriltag_detector_t`의 직접 필드로, 생성 시 고정(읽기 전용)입니다.

| 파라미터 | 타입 | 기본값 | 범위 | 설명 |
|---|---|---|---|---|
| `nthreads` | int | `1` | ≥ 1 | 검출기 작업 스레드 수. |
| `quad_decimate` | double | `2.0` | ≥ 1 | quad 검출 전 이미지 축소 배율. 클수록 빠르지만 작거나 먼 태그를 놓칠 수 있음. 디코딩은 전체 해상도 사용. |
| `quad_sigma` | double | `0.0` | — | 세그멘테이션 이미지에 적용하는 가우시안 블러 시그마(px). 노이즈가 많은 입력에는 `~0.8`이 도움. |
| `refine_edges` | bool | `true` | — | quad 에지를 강한 그래디언트에 스냅. `quad_decimate == 1`이면 무시. |
| `decode_sharpening` | double | `0.25` | — | 디코딩 이미지에 적용하는 샤프닝. 작은 태그에 도움. |

## Quad 임계값 (`qtp.*`)

세그멘테이션/quad 피팅 임계값으로, 생성 시 고정(읽기 전용)입니다.

| 파라미터 | 타입 | 기본값 | 범위 | 설명 |
|---|---|---|---|---|
| `qtp.min_cluster_pixels` | int | `5` | ≥ 1 | 이 픽셀 수 미만인 quad는 기각. |
| `qtp.max_nmaxima` | int | `10` | ≥ 1 | 픽셀 클러스터당 코너 후보 최대 수. |
| `qtp.critical_rad` | double | `0.17453293` | ≥ 0 | 직선/180°에 이 라디안 이내로 가까운 에지 쌍을 기각. `0`이면 비활성. 기본 ≈ 10°. |
| `qtp.max_line_fit_mse` | double | `10.0` | ≥ 0 | 컨투어에 직선을 피팅할 때 허용 MSE 최대값. |
| `qtp.min_white_black_diff` | int | `5` | 0–255 | 흑백 밝기 차 최소값. |
| `qtp.deglitch` | bool | `false` | — | 임계 이미지 디글리치. 매우 노이즈가 심한 입력에만 유용하며 검출을 느리게 함. |

## Family & 품질 필터

| 파라미터 | 타입 | 기본값 | 범위 | 설명 |
|---|---|---|---|---|
| `max_hamming` | int | `0` | 0–2 | 디코딩 시 보정하는 Hamming 오류 비트 최대값. 라이브러리 하드 리밋은 2이며, 그보다 크면 메모리와 오검출률이 폭증. 읽기 전용. |
| `decision_margin_min` | double | `0.0` | ≥ 0 | **동적.** `decision_margin`이 이 값 미만인 검출을 버림. 작거나 먼 태그의 저품질 디코드(오검출) 제거에 유용. `0`이면 비활성. |

## 포즈 추정

| 파라미터 | 타입 | 기본값 | 설명 |
|---|---|---|---|
| `pose_method` | string | `orthogonal_iteration` | **동적.** 태그→카메라 포즈 솔버(아래 참조). |

솔버:

| 값 | 백엔드 | 설명 |
|---|---|---|
| `orthogonal_iteration` | apriltag `estimate_tag_pose` | Lu/Hager/Mjolsness 직교 반복법. 권장 기본값. |
| `homography` | apriltag `estimate_pose_for_tag_homography` | 호모그래피 분해 기반 단발 추정. |
| `ippe_square` | `cv::SOLVEPNP_IPPE_SQUARE` | 평면 정사각 마커 전용 해석적 4점 솔버. |
| `iterative` | `cv::SOLVEPNP_ITERATIVE` | Levenberg–Marquardt PnP 정제. |

**`pose_error` 의미**는 솔버에 따라 다릅니다:

- `ippe_square` / `iterative` — RMS 재투영 오차(픽셀).
- `orthogonal_iteration` — 객체 공간 오차(apriltag 단위).
- `homography` — `0`(추정기가 오차를 반환하지 않음).

**공분산**(`pose.covariance`, 6×6 행 우선 `[x, y, z, rx, ry, rz]`)은 항상
채워집니다: 코너 재투영 야코비안으로부터 `(JᵀJ)⁻¹`를 잔차 σ²로 스케일하고,
과신을 막기 위해 `σ² ≥ 0.25 px²` 하한을 둡니다. 다운스트림에서는 `pose_error`와
공분산으로 게이팅하세요.

### 포즈 회전 오프셋

| 파라미터 | 타입 | 기본값 | 설명 |
|---|---|---|---|
| `tag_pose_rotation_rpy` | double[3] | `[0, 0, 0]` | **동적.** 태그마다 자체 프레임에 적용하는 `[roll, pitch, yaw]`(**도 단위**). |

AprilTag의 포즈 규약은 태그 z축을 태그 *안쪽*으로 향하게 두는데, 이는 응용의
프레임과 어긋나는 경우가 많습니다(예: AR은 z축이 *바깥*을 향하길 기대). 이
파라미터는 각 검출의 방향에 태그 자체 프레임 기준 고정 회전을 ROS ZYX
(`yaw · pitch · roll`) 규약으로 적용합니다:

```
R_out = R_tag · R_offset       # 방향만 회전, 위치(translation)는 불변
```

대표 사례 — z축을 태그 바깥으로 뒤집기
([MathWorks AR AprilTag 예제](https://kr.mathworks.com/help/vision/ug/augmented-reality-using-apriltag-markers.html)와 동일):

```yaml
tag_pose_rotation_rpy: [0.0, 180.0, 0.0]   # y축 180°
```

`[0, 0, 0]`(기본값)은 포즈를 그대로 둡니다. 방향만 회전하며 `position`,
`pose_error`, `covariance`는 영향받지 않습니다.

## TF 브로드캐스트

읽기 전용이며, 브로드캐스터는 생성 시 한 번 만들어집니다(또는 만들지 않음).

| 파라미터 | 타입 | 기본값 | 설명 |
|---|---|---|---|
| `publish_tf` | bool | `true` | 검출마다 TF 브로드캐스트(부모 = 이미지 `header.frame_id`, 자식 = `<tag_frame_prefix><id>`). 포즈 솔버가 실패한 검출은 생략. |
| `tag_frame_prefix` | string | `tag_` | TF 자식 프레임의 전역 기본 접두사(예: `tag_5`). 그룹이 자체 접두사를 설정하지 않은 경우 사용. |

## 태그 그룹

태그 그룹은 이 패키지의 핵심 구성 단위입니다: family, ID 범위, 물리 크기, TF
접두사를 각자 갖는 명명된 버킷으로, **검출기 하나가 여러 역할을 동시에** 담당하게
합니다. 이는 "검출기당 family 하나·크기 하나"라는 통상적 제약을 없앱니다 — 도킹
마커, 내비게이션 랜드마크, 물체 ID는 흔히 family·물리 크기·소비 노드가 다릅니다.

`tag_groups`에 이름을 나열하고 동일 이름의 블록을 추가하면 그룹이 활성화됩니다.
모든 필드는 읽기 전용입니다(생성 시 검출기의 family 테이블로 해석되어 고정).

| 필드 | 타입 | 기본값 | 범위 | 설명 |
|---|---|---|---|---|
| `family` | string | `tag36h11` | 아래 참조 | 그룹의 태그 family. |
| `id_begin` | int | `0` | ≥ 0 | 첫 태그 ID(포함). |
| `id_end` | int | `0` | ≥ 0 | 마지막 태그 ID(포함). `id_begin` 이상이어야 함. |
| `size` | double | `0.05` | > 0 | 그룹 내 모든 태그의 물리적 한 변 길이(m). 포즈 정확도는 이 값이 실제와 일치하는지에 달림. |
| `tag_frame_prefix` | string | `""` | — | 그룹별 TF 접두사. 비우면 전역 `tag_frame_prefix`로 폴백. |

지원 `family` 값: `tag16h5`, `tag25h9`, `tag36h10`, `tag36h11`,
`tagCircle21h7`, `tagCircle49h12`, `tagCustom48h12`, `tagStandard41h12`,
`tagStandard52h13`.

**동작**

- **family·크기 혼합.** 선언된 각 family는 정확히 한 번 로드되며, 디코드된 모든
  태그는 `(family, ID)`로 원래 그룹에 배정됩니다.
- **family 공유.** ID 범위가 겹치지 않는 한 두 그룹이 같은 `family`를 공유할 수
  있습니다.
- **그룹별 TF 네임스페이스.** 각 그룹은 자체 접두사로 발행할 수 있습니다(예:
  `tag_*` vs `dock_*`).
- **허용목록 시맨틱.** 선언된 어떤 그룹의 family/ID에도 속하지 않는 태그는 조용히
  버려집니다 — 주변의 무관한 피듀셜이 토픽을 오염시키지 않습니다.
- **라우팅.** 발행되는 모든 `AprilTagDetection`은 매칭된 `group`과 해석된
  `tf_frame_id`를 포함하므로, 다운스트림 노드는 ID 범위를 하드코딩하지 않고 역할로
  필터링합니다.

### 예시 — 랜드마크 + 도킹 마커

같은 카메라로 보는 10 cm `tag36h11` 내비게이션 랜드마크와 5 cm `tag25h9` 도킹
마커를, 검출기 두 개를 돌리지 않고도 TF·검출 토픽·다운스트림에서 깔끔하게
분리합니다.

```yaml
apriltag_detector:
  ros__parameters:
    publish_tf: true
    tag_frame_prefix: "tag_"            # 전역 기본값 ('landmarks'가 사용)
    tag_groups: ["landmarks", "dock"]

    landmarks:
      family: tag36h11
      id_begin: 0
      id_end: 99
      size: 0.10                        # 10 cm 벽면 마커
      # tag_frame_prefix 생략 -> 전역 "tag_" 사용
      # TF: tag_0 … tag_99   |   detection.group="landmarks", tf_frame_id="tag_<id>"

    dock:
      family: tag25h9
      id_begin: 100
      id_end: 149
      size: 0.05                        # 5 cm 도킹 피듀셜
      tag_frame_prefix: "dock_"
      # TF: dock_100 … dock_149   |   detection.group="dock", tf_frame_id="dock_<id>"
```

이 설정에서 내비게이션 스택은 `tag_*` 프레임만 수신하고, 도킹 컨트롤러는
`detections`에서 `group == "dock"`로 필터링해 `tf_frame_id`를 그대로 조회하며,
`0..99` 범위 밖의 낯선 `tag36h11` ID는 버려집니다.
