# cross_compile_demo

CMake 交叉编译学习工程：**一套 CMakeLists.txt，原生/x86 与交叉/aarch64 双产物**，没有 ARM 板时用 qemu 伪板运行验证。

工程按学习主题拆成多个子工程，每个子工程有自己独立的 README（细节、用法、依赖都在里面）：

## 子工程导航

| 子工程 | 可执行文件（CMake target） | 学什么 / 一句话 |
|---|---|---|
| [src/compile_demo](src/compile_demo/README.md) | `cross_compile_demo` | 纯 C++ 自报编译架构 + STL 链路验证（交叉编译入口） |
| [src/cuda_demo](src/cuda_demo/README.md) | `floatx_demo` / `vec_add_demo` / `rgb2gray_demo` | CUDA GPU 实验：floatx 类型、向量加法、灰度转换（内存布局/合并访问） |
| [src/transform_demo](src/transform_demo/README.md) | `transform_demo` | 双目外参 R/T 的坐标变换推导（纯 C++ 数学，无依赖） |
| [src/opencv_demo/fast_check_chessboard](src/opencv_demo/fast_check_chessboard/README.md) | `fast_check_chessboard` | 把 OpenCV 接进交叉工具链；棋盘格快速预检 |
| [src/opencv_demo/draw_points](src/opencv_demo/draw_points/README.md) | `draw_points` | 标定引导框（PromptBox）；静态数据表 + map 组合键 |
| [src/opencv_demo/mono_calibrator](src/opencv_demo/mono_calibrator/README.md) | `mono_calibrator` | 单目相机内参标定（张正友法：K/D/RMS） |
| [src/opencv_demo/stereo_calibrator](src/opencv_demo/stereo_calibrator/README.md) | `stereo_calibrator` | 双目标定：单目内参 → stereoCalibrate → R/T/E/F + 校正 |
| [src/opencv_demo/handeye_calibrator](src/opencv_demo/handeye_calibrator/README.md) | （尚未接入构建） | 手眼标定 AX=XB 公式推导（头文件注释）；骨架阶段 |

> 需要：`cmake ≥ 3.20`、`g++-aarch64-linux-gnu`；CUDA 部分需要宿主 nvcc（CUDA 工具包）与**目标侧** CUDA 头文件/库（在虚拟根 `/sysroot` 里，见下文）。OpenCV 部分需要**目标侧** aarch64 版 OpenCV（`/opt/3rdparty/OpenCV`）。伪板运行需要 `qemu-user`——没装就装上：`sudo apt install qemu-user`。各子工程的具体依赖见其 README。

## 快速开始

```bash
# 首次准备：交叉工具链 + qemu 伪板运行
sudo apt install g++-aarch64-linux-gnu qemu-user

# 原生编译（x86_64）：纯 C++（不含 CUDA/OpenCV 目标）
./build.sh native

# 交叉编译（aarch64）：编译并安装所有交叉 target 到 install-cross/
./build.sh cross

# 伪板运行交叉产物（qemu-aarch64 仿真，无需 ARM 板）
./build.sh run                  # 默认 cross_compile_demo
./build.sh run fast_check_chessboard
./build.sh run draw_points src/opencv_demo/draw_points/test_images/lena.jpg out_boxes
./build.sh run mono_calibrator src/opencv_demo/mono_calibrator/test_images/left 11 8 30.0 8
./build.sh run stereo_calibrator src/opencv_demo/stereo_calibrator/test_images

# CTest：原生 + 交叉（qemu 仿真）各跑一遍
./build.sh test

# 清理所有 build-*/ 和 install-*/
./build.sh clean
```

注意：

- **伪板运行需要 qemu-user**：`sudo apt install qemu-user`。
- **GPU 目标在容器里跑不了 kernel**：容器无 GPU、qemu 也不仿真 GPU，只能编/链/验架构；真跑要上 Orin 板。CUDA 产物的运行方式（target 已拆成 `floatx_demo` / `vec_add_demo` / `rgb2gray_demo`）见 [src/cuda_demo/README.md](src/cuda_demo/README.md)。

## 项目结构

```
.
├── CMakeLists.txt                          # 顶层：project + enable_testing + add_subdirectory 各子工程
├── build.sh                                # 一键脚本：native/cross/run/test/clean
├── run-on-qemu.sh                          # 伪板运行脚本（qemu-aarch64 -L …）
├── src/
│   ├── compile_demo/                       # 主 target（cross_compile_demo）：自报架构 + STL 验证
│   ├── cuda_demo/                          # CUDA 实验：floatx / vec_add / rgb2gray
│   ├── transform_demo/                     # 双目外参 R/T 坐标变换数学 demo
│   └── opencv_demo/                        # OpenCV 系列子工程
│       ├── fast_check_chessboard/          # 棋盘格快速预检
│       ├── draw_points/                    # 引导框画框
│       ├── mono_calibrator/                # 单目内参标定
│       ├── stereo_calibrator/              # 双目标定
│       └── handeye_calibrator/             # 手眼标定（骨架，尚未接入 CMake）
├── toolchains/
│   └── aarch64-linux-gnu.toolchain.cmake   # 交叉工具链定义（逐行注释）
│
├── build-native/  install-native/          # x86_64 产物（.gitignore 已忽略）
└── build-cross/   install-cross/           # aarch64 产物（.gitignore 已忽略）
```

### build.sh 注入的环境变量：虚拟根目录设计

目标板子的文件系统布局，在构建容器里用一套虚拟目录复刻，toolchain 用 `$ENV{}` 读取：

| 环境变量 | 本容器值 | 意义 |
|---|---|---|
| `SYSROOT` | `/sysroot` | 虚拟的板子 `/`：完整 aarch64 rootfs，含 `/usr/local/cuda-12.2` 的 **aarch64** CUDA 头文件/库 |
| `THIRD_PARTY_LIBRARIES_PATH` | `/opt/3rdparty` | 板子上第三方库的落点（`find_package`/`find_library` 会到这些根里找） |
| `INSTALL_PATH` | `/opt/install` | 板子上自家产物的安装目录 |
| `SYSTEM_TAG` | `orin-8.6.2`（容器注入） | 目标板系统版本，toolchain 据此选 CUDA 版本分支 |

前三个由 build.sh 在 configure 前 `export`，最后一个由容器/构建环境注入。**绕开 build.sh 直接跑 cmake 时 `SYSROOT` 未导出，CUDA 段 configure 会挂**（见踩坑记录）。

## 核心原理（全工程共用）

### 1. CMake 的"两阶段"
```
cmake -S . -B build-cross -DCMAKE_TOOLCHAIN_FILE=toolchains/….cmake   ← configure
cmake --build build-cross                                            ← build
```
- **configure**：读 CMakeLists.txt（+ toolchain），生成 Makefile 与 `CMakeCache.txt`
- **build**：调用 make 真正编译链接。CMake 本身不编译，只生成构建系统
- toolchain 文件在 `project()` **之前**加载。

### 2. 交叉产物没有板也能跑
```
qemu-aarch64 -L /usr/aarch64-linux-gnu ./install-cross/…/cross_compile_demo
```
- 动态链接的产物需要 **目标架构的动态加载器** `ld-linux-aarch64.so.1`，宿主 x86 没有
- `-L <目录>` 让 qemu 去指定目录找（等价于板子的根文件系统）；本工程的 `run-on-qemu.sh` 默认用 `/usr/aarch64-linux-gnu`，想换伪板根目录就 `export QEMU_LD_PREFIX=<目录>`（如 `QEMU_LD_PREFIX=/sysroot` 即用虚拟板根）
- 配合 `CMAKE_CROSSCOMPILING_EMULATOR`，CTest 自动挂 emulator，测试不用上板

### 3. 查找策略三兄弟（toolchain.cmake 里最容易问倒人的部分）
| 变量 | 值 | 含义 |
|---|---|---|
| `CMAKE_FIND_ROOT_PATH_MODE_PROGRAM` | `NEVER` | `find_program` 只在 build 机找（工具要在 build 机上执行） |
| `CMAKE_FIND_ROOT_PATH_MODE_LIBRARY` | `ONLY` | `find_library` 只在目标侧找，绝不碰宿主 x86 库 |
| `CMAKE_FIND_ROOT_PATH_MODE_INCLUDE` | `ONLY` | `find_path`/`find_file` 只在目标侧找 |
| `CMAKE_FIND_ROOT_PATH` | `$ENV{SYSROOT} / $ENV{THIRD_PARTY_LIBRARIES_PATH} / $ENV{INSTALL_PATH}` | 目标侧允许搜索的"根"：虚拟的板根 + 第三方库目录 + 安装目录 |

## 踩坑记录（都是真跑出来的）

| 现象 | 根因 | 解法 |
|---|---|---|
| x86 上 `Exec format error` | x86 内核不认 aarch64 ELF | 用 `qemu-aarch64` 跑，属正常现象 |
| qemu 报 `Could not open /lib/ld-linux-aarch64.so.1` | 宿主上缺目标架构动态加载器 | `-L` 指定板子根目录（本工程 `run-on-qemu.sh` 已处理） |
| 链接报 `skipping incompatible ... libcudart.so ... cannot find -lcudart` | `-I/-L` 指向了宿主 **x86** 的 CUDA 目录 | `-I/-L` 一律走 `${CMAKE_SYSROOT}/...`，且必须 `export SYSROOT=/sysroot` |
| CUDA configure 报 `Check for working CUDA compiler ... - broken` | 绕开 build.sh 直接 cmake，`SYSROOT` 未导出，CUDA 试编退回 x86 | 用 build.sh，或手动 export 三个环境变量再 configure |
| `nvcc: not found` | nvcc 不在 PATH | native 不需要 nvcc；cross 由 toolchain 显式指定绝对路径 |
| 板上跑报 `invalid device function` | `CUDA_ARCHITECTURES` 没显式设置，CMake 兜底猜了一个（如 52） | CMakeLists 里给目标设 `CUDA_ARCHITECTURES 87`（cmake 缓存里的 52 就是兜底值） |
| `cmake --install 报 Not a file: …/cmake_install.cmake` | `--install` 参数应为**构建目录**；目的地归 `CMAKE_INSTALL_PREFIX` 管 | `-DCMAKE_INSTALL_PREFIX=… 配置` + `cmake --install <build 目录>` |
| 重配置提示 `Manually-specified variables were not used: CMAKE_TOOLCHAIN_FILE` | 首次已写进缓存，属正常提醒 | 忽略即可 |
| `find_package(OpenCV)` 找不到 | 宿主没有 x86 OpenCV 头/库；交叉版在 `/opt/3rdparty` | 确认 `/opt/3rdparty/OpenCV/lib/cmake/opencv4/OpenCVConfig.cmake` 存在 |
| 交叉链接报 `undefined reference to deflateInit_/png_*/jpeg_*` | OpenCV 动态库依赖 zlib/jpeg/png/webp，不在默认搜索路径 | 用 `--sysroot=/sysroot`（完整 rootfs 里有这些 aarch64 系统库），并显式 `-I/-L` 到 `/opt/3rdparty` |
| 链接 `-lopencv_calib3d` 报 `undefined reference to cv::Feature2D/…flann…` | `calib3d` 隐式依赖 `features2d`、`flann` | 手动链接时补 `-lopencv_features2d -lopencv_flann`（CMake 里 `${OpenCV_LIBS}` 会扁平化带上） |
| qemu 运行报 `libopencv_*.so.409: cannot open shared object file` | OpenCV 库在 `/opt/3rdparty`，超出 qemu `-L <rootfs>` 的覆盖 | qemu 加 `-E LD_LIBRARY_PATH=/opt/3rdparty/OpenCV/lib`（build.sh 封装好了） |
| qemu 运行报 `libjpeg.so.8 / libpng16 … : not found` | 这些系统库只在完整 rootfs `/sysroot`，qemu 默认 `-L /usr/aarch64-linux-gnu` 缺 | `export QEMU_LD_PREFIX=/sysroot` 让 qemu 用虚拟板根（build.sh 封装好了） |

## 常问速查

- **原生和交叉能共用 build 目录吗？** 不能。`CMakeCache.txt` 会污染，必须分目录（脚本已强制）
- **产物架构怎么一眼确认？** `file <二进制>` → `ELF 64-bit LSB pie executable, ARM aarch64`
- **改 toolchain 后没生效？** 删掉对应 build 目录重 configure（缓存里旧编译器值还在）
- **CTest 里怎么知道在跑原生还是交叉？** configure 时若加载了 toolchain，`CMAKE_CROSSCOMPILING=TRUE`
- **为什么 `./build.sh native` 之后没有 CUDA 目标？** CUDA 只在交叉构建启用；native 是纯 C++（x86、无 GPU，也不需要 nvcc）
- **CUDA 目标在本容器能跑吗？** 只能编/链/验架构；真跑 kernel 需上 Orin 板（无 GPU，qemu 也不仿 GPU）
- **换板子/显卡怎么改？** 算力改 CMakeLists 的 `CUDA_ARCHITECTURES`；换 CUDA 版本改 toolchain 的 `SYSTEM_TAG` 分支，并保证虚拟 sysroot 里有对应的 `usr/local/cuda-<版本>`

## 验证环境

| 项 | 值 |
|---|---|
| 宿主 | x86_64, Ubuntu 22.04.4 LTS (jammy) |
| CMake | 3.28.3，「configure + build」两阶段标准流程 |
| cross 工具链 | `aarch64-linux-gnu-g++` 11.4.0（glibc 目标为 aarch64） |
| CUDA 工具包 | 宿主 x86 12.2.140（只作编译工具, 路径：/usr/local/cuda-12.2/bin/nvcc）；目标侧 aarch64 12.2 在虚拟板 `/sysroot/usr/local/cuda-12.2` |
| OpenCV | 4.9.0 **aarch64 交叉版**，位于 `/opt/3rdparty/OpenCV`（头文件 `include/opencv4`、动态库 `lib/*.so.409`；`calib3d/imgproc/imgcodecs/core` 及间接 `features2d`/`flann`） |
| `SYSTEM_TAG` | `orin-8.6.2`（toolchain 走 CUDA 12.2 分支） |
| GPU | 容器内无（无 `/dev/nvidia*`、无 `nvidia-smi`） |
| 仿真 | qemu-user；`run-on-qemu.sh` 可用 `QEMU_LD_PREFIX=/sysroot` 指定伪板根目录；OpenCV 库用 `LD_LIBRARY_PATH=/opt/3rdparty/OpenCV/lib` 补 |
| 验证结果 | 原生/cross CTest 各 1/1 Passed；cross 产出全部已接入 target（cross_compile_demo / transform_demo / floatx_demo / vec_add_demo / rgb2gray_demo / fast_check_chessboard / draw_points / mono_calibrator / stereo_calibrator）；`file` 确认 aarch64 架构、CUDA 目标内嵌 sm_87；`fast_check_chessboard` 在 qemu 下对 36 张测试图 36/36 检出棋盘格 |

## 交叉编译笔记学习
https://docs.qq.com/doc/DQ2ZvQm9NVnJHS01W