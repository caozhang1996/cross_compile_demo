# handeye_calibrator — 手眼标定（AX = XB）

← 返回 [根 README](../../../README.md)

**目前状态：骨架阶段**——`include/handeye_calibrator.h` 里放了完整的 `A·X = X·B` 公式推导注释；
类实现与 `main.cpp` 还是空壳，**尚未接入 `CMakeLists.txt` 与 `build.sh`**（暂时编不出可执行文件）。

目录结构：

```
handeye_calibrator/
├── include/handeye_calibrator.h   # 类声明 + 完整数学推导注释
└── src/
    ├── handeye_calibrator.cpp     # 待实现
    └── main.cpp                   # 待实现
```

## 它是干什么的

求 **相机坐标系 c 到"相机所固连的机器人刚体"坐标系 h 的固定变换 `X = T_{h←c}`**（代码里叫 `c2h`）。

本工程售后流程的约定（详见头文件注释）：

- 相机固定在机器人本体（头/腰/背），采集时机器人不动；手持标定板移动，板上有反光球 marker。
- 数据源（VRPN）：
  - `h2r`（`T_{r←h}`）← `/vrpn/s2_head/pose`（头部反光球 `s2_head`）
  - `m2r`（`T_{r←m}`）← `/vrpn/marker_board/pose`（标定板反光球 `marker_board`）
  - `b2c`（`T_{c←b}`）← 每帧图像 `solvePnP`（棋盘 → 相机）
  - 其中 `r` = VRPN 参考系；`h`/`m`/`b`/`c` 分别是头部、板上反光球、棋盘、相机的坐标系。
- 采集 12 组后标定（h2r 保持恒定，m2r 随板动变化）。

## 公式速览（完整推导见 [handeye_calibrator.h](include/handeye_calibrator.h)）

```
闭环：  T_{m←b} = T_{m←h} · T_{h←c} · T_{c←b} = A_i · X · B_i
        A_i = h2m_i = inv(m2r_i) · h2r_i，B_i = b2c_i
K 固定：A_i · X · B_i = A_j · X · B_j  ⇒  整理成  A·X = X·B
        （A = A_j⁻¹A_i，B = B_j B_i⁻¹）
拆旋转：R_A R_X = R_X R_B
拆平移：(R_A − I) t_X = R_X t_B − t_A
求解：  至少 3 个不同姿态（≥2 次转轴不平行运动）→ 先解 R_X，再线性解 t_X
验证：  b2m = A_i·X·B_i 应全部 ≈ 同一个常数 K（板→反光球）
```

关键点：

- 若直接用 `h2r`（常数）当 A 会退化（`A ≈ I`，无信息）；必须用 `h2m = inv(m2r)·h2r` 制造相对变化。
- "眼在机器上（头/腰/背）"与"眼在手上"数学同构：只要求相机-刚体、棋盘-marker 分别刚性固连。
- 输出的 `X = c2h` 是相机→头部反光球刚体的变换；若要相机→躯干外参，还需反光球刚体→躯干的固定安装变换。

## 后续接入构建

待实现 `HandEyeCalibrator::CalibrateHandEye` 后，在本目录加 `CMakeLists.txt` 定义 `add_executable(handeye_calibrator ...)`，
并在 `src/opencv_demo/CMakeLists.txt` 里 `add_subdirectory(handeye_calibrator)`、`build.sh` 的 `run` 分支加对应项（和 mono/stereo 一样的 OpenCV 环境：`setup_opencv_env`）。