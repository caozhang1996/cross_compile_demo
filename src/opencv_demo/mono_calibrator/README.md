# mono_calibrator — 单目相机内参标定（张正友法）

← 返回 [根 README](../../../README.md)

**它是什么**：给一批棋盘格图像，标定**一台相机自己的内参**（内参矩阵 K、畸变系数 D）与重投影误差 RMS。
流程：读图像目录 → `MonoCalibrator::CalibrateCamera` → 张正友法（`cv::calibrateCamera`）算出 K/D/RMS。

目录结构：

```
mono_calibrator/
├── include/mono_calibrator.h      # MonoCalibrator 类声明
├── src/
│   ├── main.cpp                   # 读图、解析参数、调用标定、打印结果
│   └── mono_calibrator.cpp        # CalibrateCamera 实现
└── test_images/{left,right}/      # 测试图（各 18 张，1920×1536）
```

## 内部做了什么

`MonoCalibrator::CalibrateCamera(images, board_width, board_height, square_size, num_dist_params, K, D, rms)`：

1. **造世界坐标**：棋盘角点 `(x·格子, y·格子, 0)`，z=0 平面（`square_size` 单位 mm）。
2. **找角点**：每张图 `cv::findChessboardCorners` + `cv::cornerSubPix` 精化到亚像素，
   攒成 世界点 ↔ 像素点 的配对。有效图 < 3 张直接失败。
3. **选畸变模型**（5 / 8 / 14 参数）：
   - 5 → 默认（k1 k2 p1 p2 k3）
   - 8 → `CALIB_RATIONAL_MODEL`（k1..k6 + p1,p2）
   - 14 → `CALIB_RATIONAL_MODEL | CALIB_THIN_PRISM_MODEL | CALIB_TILTED_MODEL`
4. **算内参**：`cv::calibrateCamera(...)` 输出 `camera_matrix`(K)、`dist_coeffs`(D)、`rms`。

## 怎么跑

```bash
./build.sh cross
# 全部透传：<图像目录> [棋盘宽] [棋盘高] [格子mm] [畸变数]
./build.sh run mono_calibrator
./build.sh run mono_calibrator src/opencv_demo/mono_calibrator/test_images/left 11 8 30.0 8
```

main.cpp 内置默认值：目录 `src/opencv_demo/mono_calibrator/test_images/left`、棋盘内角 `11×8`、格子 `30.0mm`、畸变 `8` 参数。
（路径相对工程根目录——`./build.sh run` 从工程根启动。）

**输出**：打印内参矩阵 K、畸变系数 D、重投影误差 rms（当前 main.cpp 只打印，不落盘）。

## 注意

- 棋盘参数（内角数、格子尺寸）与实际标定板一致，否则标定出来的参数无意义。
- 图像质量直接决定结果：棋盘要**铺满画面多区域**、姿态多样（尤其要有俯仰倾斜），否则畸变系数容易爆表、RMS 超线。
- OpenCV 依赖/运行环境（aarch64 OpenCV 在 `/opt/3rdparty/OpenCV`；`LD_LIBRARY_PATH`、`QEMU_LD_PREFIX=/sysroot` 由 build.sh 的 `setup_opencv_env` 注入）同 [fast_check_chessboard / 依赖清单](../fast_check_chessboard/README.md)。