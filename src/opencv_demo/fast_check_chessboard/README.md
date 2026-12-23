# fast_check_chessboard — 把 OpenCV 接进交叉工具链

← 返回 [根 README](../../../README.md)

**它是什么**：[main.cpp](main.cpp) 里实现了一个棋盘格**快速预检**程序：纯 CPU 逐张读图，用 OpenCV 的 `cv::findChessboardCorners(..., CALIB_CB_FAST_CHECK | CALIB_CB_ADAPTIVE_THRESH)` 判断"图上有没有棋盘格"，遍历目录下全部图片、逐张打印结果并汇总。**只问"有/没有"、不抠角点坐标**——正是标定流水线里"引导摆板/抽检废图"的那道快闸门。这个 demo 的意义：**本工程第一次把第三方库（OpenCV）编排进交叉构建**，打通"依赖在 `/opt/3rdparty`、头文件/库都是 aarch64"这条线。棋盘定位为**本工程自己的 `main.cpp` 里那个 `FastCheckChessboardCorners()` 函数**（`cv::cvtColor` 转灰 → `cv::findChessboardCorners` 带两个 flag）。

## 依赖清单（交叉态下逐个能对上才跑得起来）

**编译期（build 机）**

| 依赖 | 位置 | 说明 |
|---|---|---|
| aarch64 版 OpenCV 4.9.0 | `/opt/3rdparty/OpenCV` | `find_package(OpenCV REQUIRED)` 找到（它的 CMake 配置在 `lib/cmake/opencv4/OpenCVConfig.cmake`）|
| `libopencv_{calib3d,imgproc,imgcodecs,core}.so` | 同上 `lib/` | `target_link_libraries(... ${OpenCV_LIBS})` 自动带上，且按依赖扁平化会间接引入 `features2d`、`flann` |
| OpenCV 头文件 | `/opt/3rdparty/OpenCV/include/opencv4` | `OpenCV_INCLUDE_DIRS` 已含括，无需手写 `-I` |
| C++ 标准 | — | main.cpp 用了 `std::filesystem`，CMake 里 `target_compile_features(... cxx_std_17)` 锁定 |

**运行期（qemu 伪板 / 真板）**

| 依赖 | 来源 | 谁注入 |
|---|---|---|
| OpenCV 动态库 `.so.409` | `/opt/3rdparty/OpenCV/lib`（不在 qemu `-L` 默认覆盖的 rootfs 里）| build.sh 里 `LD_LIBRARY_PATH=$THIRD_PARTY_LIBRARIES_PATH/OpenCV/lib` |
| libjpeg / libpng / libwebp / zlib 等系统库 | 只在**完整** rootfs `/sysroot` 里；qemu 默认 `-L /usr/aarch64-linux-gnu` 缺它们 | build.sh 里 `QEMU_LD_PREFIX=/sysroot`（run-on-qemu.sh 支持用该变量换根目录）|
| qemu-user | 宿主 | `sudo apt install qemu-user` |

> **为什么 `-L` 不够还要 `LD_LIBRARY_PATH`？** qemu 的 `-L <rootfs>` 只负责"板子的系统库"，而 `/opt/3rdparty/OpenCV/lib` 是构建容器的虚拟三方库落点、不在 rootfs 内，得用 guest 动态加载器认识的 `LD_LIBRARY_PATH` 补上。

## 怎么跑

```bash
./build.sh cross                         # 编译 + 安装，产物出现在 install-cross/lib/cross_compile_demo/
./build.sh run fast_check_chessboard                        # 默认扫 test_images（36 张 11×8 棋盘图）
./build.sh run fast_check_chessboard /path/to/my_images 11 8   # 自定义目录 + 棋盘内角数
```

输出形如 `[有棋盘格  ] <文件>`，结尾汇总 `共 N 张，检测到棋盘格 M 张`。实测 36/36 全检出。

**参数**：`<图像目录> [棋盘内角 宽 高]`，默认目录 `test_images`、内角 `11×8`（图在 `test_images/left|right/`，各 18 张）。

**动手改的落点**：`src/opencv_demo/CMakeLists.txt` 里 `find_package(OpenCV)`，本目录 `CMakeLists.txt` 里 `add_executable(fast_check_chessboard ...)`；build.sh 的 `run` 分支有 `fast_check_chessboard` 选择，顺带处理 `LD_LIBRARY_PATH` 与 `QEMU_LD_PREFIX`。

## 一个诚实的提醒

`CALIB_CB_FAST_CHECK` 是**快速粗判，可能漏检**（真棋盘被当没有）。标定"正式采集"要的是不漏——那一步用 `CALIB_CB_FILTER_QUADS`（带四边形精校验，更慢但更可靠）。本 demo 定位是"预检/演示"，取舍注明在这里。