# stereo_calibrator — 双目标定（内参 + 相对外参 R/T）

← 返回 [根 README](../../../README.md)

**它是什么**：对一组成对棋盘格图做**双目相机标定**。内部依次做：
① 左右目各自单目标定得内参 `K1/D1`、`K2/D2` → ② `cv::stereoCalibrate` 解两相机相对外参数 `R/T/E/F` →
③ 逐图重投影 RMS 验证 + 姿态多样性检查 → ④ `stereoRectify` / `initUndistortRectifyMap` 算校正参数 → ⑤ 参数合理性校验。

目录结构：

```
stereo_calibrator/
├── include/
│   ├── stereo_calibrator.h    # StereoCalibrator 类（标定流程主入口）
│   ├── mono_calibrator.h      # 单目标定（左右目各自调用）
│   └── utils.h                # 旋转矩阵→欧拉角、姿态丰富度判断
├── src/
│   ├── main.cpp               # 读一个 test_images 根路径，自动拼 left/right 子目录后调用标定
│   ├── stereo_calibrator.cpp  # 主流程 LoadImagePoints→CalibMonoCamsByData→StereoCalibrate→rectify
│   ├── mono_calibrator.cpp    # 单目内参标定
│   └── utils.cpp              # ConvertRotationMatrixToEulerAngles / JudgePoseRichness
└── test_images/{left,right}/  # 左右目各 18 张（1920×1536）
```

## 内部流程

1. **读角点** `LoadImagePoints`：每对图找棋盘角点 + `cornerSubPix`，存世界点/左右像素点。
2. **单目内参** `CalibMonoCamsByData`：左右目分别用 `MonoCalibrator` 标定得到 `K1/D1`、`K2/D2`。
3. **双目标定** `StereoCalibrate`：`cv::stereoCalibrate` 解出 `R、T、E、F` 和 `rms`；
   之后逐图用 `solvePnP` + `projectPoints` 算每个姿态的重投影误差，并做姿态多样性检查。
4. **立体校正** `cv::stereoRectify` → 输出 `R1/R2/P1/P2/Q`；`cv::initUndistortRectifyMap` → 生成重映射表。
5. **参数校验** `ValidateParams`：检查左右目主点、双目主点偏移与基线等是否合理。

固定参数（`stereo_calibrator.h` 成员默认值）：棋盘内角 `11×8`、格子 `30.0mm`、畸变 `8` 参数、`rms_threshold_=0.4`、姿态多样性阈值 `20°`。

## 怎么跑

```bash
./build.sh cross
# 只传一个 test_images 根路径，main 内部自动拼接 left/ right/ 子目录
./build.sh run stereo_calibrator
./build.sh run stereo_calibrator src/opencv_demo/stereo_calibrator/test_images
```

**main.cpp 默认路径**：`src/opencv_demo/stereo_calibrator/test_images`（相对工程根目录）。

**打印**：左右单目 rms、`stereo rms`、逐图 `rms_error`、姿态角度范围、`T` 的 tx/ty/tz、`P1`/`P2` 等。

> 关于 `T` 的方向：`cv::stereoCalibrate` 输出的 R、T 满足 `X2 = R·X1 + T`（第一相机系 → 第二相机系）；取 `X1=0`（左光心）得 `X2=T`，所以 **T 是左相机光心在右相机坐标系里的位置**，`tx` 的符号/大小即基线与方向。正常水平双目（右相机在右）时 `tx<0`，`|tx|` 为两镜头间距。

## 注意

- **图像对**：left/right 数量必须相同、同名配对（按文件名排序对应）。
- 棋盘要摆出足够的姿态变化（尤其俯仰 pitch），否则 `JudgePoseRichness` 会拒绝。
- OpenCV 依赖/运行环境同 [fast_check_chessboard / 依赖清单](../fast_check_chessboard/README.md)（`LD_LIBRARY_PATH`、`QEMU_LD_PREFIX=/sysroot` 由 `build.sh` 的 `setup_opencv_env` 注入）。