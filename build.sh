#!/usr/bin/bash
# 交叉编译演示工程 —— 一键构建/运行脚本
#
# 用法：
#   ./build.sh native   # 原生编译（x86_64）并安装到 install-native/，运行
#   ./build.sh cross    # 交叉编译（aarch64），产物安装到 install-cross/
#   ./build.sh run                # 伪板运行 cross 产物（qemu-aarch64），默认 cross_compile_demo
#   ./build.sh run cuda_demo      # 伪板运行 GPU demo（cuda_demo，CPU 降级分支）
#   ./build.sh run fast_check_chessboard [图像目录]     # 伪板运行 OpenCV 棋盘格检测
#   ./build.sh run draw_points <输入图像> <输出文件夹>    # 伪板运行 OpenCV 画引导框 demo
#   ./build.sh run mono_calibrator <输入图像> <输出参数>  # 伪板运行 OpenCV 单目标定 demo
#   ./build.sh test     # CTest：原生 + cross 各跑一遍
#   ./build.sh clean    # 删除 build-*/ 和 install-*/
#
# 背后机制：
#   cmake 分两阶段——configure 读 CMakeLists.txt(+toolchain) 生成 Makefile，
#   build 调用 make 真正编译。原生与交叉必须用不同构建目录，
#   否则 CMakeCache.txt 相互污染。

set -e

SRC_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# 虚拟根目录: 相当于把这个文件夹当成目标板子的 `/`
export SYSROOT=/sysroot

# 虚拟的第三方库路径和包安装路径
export THIRD_PARTY_LIBRARIES_PATH=/opt/3rdparty
export INSTALL_PATH=/opt/install

NATIVE_DIR="$SRC_DIR/build-native"
NATIVE_INSTALL="$SRC_DIR/install-native"
CROSS_DIR="$SRC_DIR/build-cross"
CROSS_INSTALL="$SRC_DIR/install-cross"
TOOLCHAIN="$SRC_DIR/toolchains/aarch64-linux-gnu.toolchain.cmake"

# 目标名 = ${PROJECT_NAME} = cross_compile_demo；
# CMakeLists.txt 里 install RUNTIME DESTINATION lib/${PROJECT_NAME}
NATIVE_BIN="$NATIVE_INSTALL/lib/cross_compile_demo/cross_compile_demo"
CROSS_BIN="$CROSS_INSTALL/lib/cross_compile_demo/cross_compile_demo"
CUDA_BIN="$CROSS_INSTALL/lib/cross_compile_demo/cuda_demo"

FAST_CHECK_BIN="$CROSS_INSTALL/lib/cross_compile_demo/fast_check_chessboard"
# OpenCV 棋盘格检测的测试图目录（demo 相对路径基于它，见 main.cpp 默认值）
FAST_CHECK_IMAGES="$SRC_DIR/src/opencv_demo/fast_check_chessboard/test_images"

DRAW_POINTS_BIN="$CROSS_INSTALL/lib/cross_compile_demo/draw_points"
# OpenCV draw_points demo 的测试图目录
DRAW_POINTS_IMAGES="$SRC_DIR/src/opencv_demo/draw_points/test_images"

MONO_CALIBRATOR_BIN="$CROSS_INSTALL/lib/cross_compile_demo/mono_calibrator"
# OpenCV mono_calibrator demo 的测试图目录
MONO_CALIBRATOR_IMAGES="$SRC_DIR/src/opencv_demo/mono_calibrator/test_images/right"

STEREO_CALIBRATOR_BIN="$CROSS_INSTALL/lib/cross_compile_demo/stereo_calibrator"
# OpenCV stereo_calibrator demo 的测试图目录
STEREO_CALIBRATOR_IMAGES="$SRC_DIR/src/opencv_demo/stereo_calibrator/test_images"

configure_native() {
    cmake -S "$SRC_DIR" -B "$NATIVE_DIR" \
          -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX="$NATIVE_INSTALL"
}

configure_cross() {
    # -DCMAKE_TOOLCHAIN_FILE=... 就是交叉编译的开关（只在此处出现）
    cmake -S "$SRC_DIR" -B "$CROSS_DIR" \
          -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX="$CROSS_INSTALL" \
          -DCMAKE_TOOLCHAIN_FILE="$TOOLCHAIN"
}

case "${1:-all}" in
  native)
    configure_native
    cmake --build "$NATIVE_DIR"              # build 阶段：调 make 编译
    cmake --install "$NATIVE_DIR"            # 参数=构建目录（生成脚本所在地）
    echo "✓ 产物: $NATIVE_BIN"
    "$NATIVE_BIN"
    ;;
  cross)
    configure_cross
    cmake --build "$CROSS_DIR"
    cmake --install "$CROSS_DIR"
    echo "✓ 产物: $CROSS_BIN"
    file "$CROSS_BIN"                        # 用 file 确认 ELF 架构
    ;;
  run)
    # ./build.sh run [cross_compile_demo|cuda_demo|fast_check_chessboard|draw_points] [参数…]
    # 按 $2 选跑哪个交叉产物；不传默认 cross_compile_demo
    #
    # OpenCV 两个 demo（fast_check/draw_points）都要这两行环境变量：
    #   ① OpenCV 库在 /opt/3rdparty 下，超出 -L 覆盖范围，需 LD_LIBRARY_PATH 补
    #   ② 它依赖的系统库（libjpeg/libpng/libwebp/zlib 等）只在完整 rootfs 里，
    #      run-on-qemu.sh 默认的 /usr/aarch64-linux-gnu 缺它们 → QEMU_LD_PREFIX 指到 /sysroot
    setup_opencv_env() {
      export LD_LIBRARY_PATH="$THIRD_PARTY_LIBRARIES_PATH/OpenCV/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
      export QEMU_LD_PREFIX=/sysroot
    }

    case "${2:-}" in
      cuda_demo)
        RUN_BIN="$CUDA_BIN"
        RUN_ARGS=()                        # cuda_demo 无额外参数
        ;;
      fast_check_chessboard)
        RUN_BIN="$FAST_CHECK_BIN"
        setup_opencv_env
        # 可传自定义图像目录，默认 test_images
        RUN_ARGS=("${3:-$FAST_CHECK_IMAGES}")
        ;;
      draw_points)
        RUN_BIN="$DRAW_POINTS_BIN"
        setup_opencv_env
        # 例：./build.sh run draw_points "src/opencv_demo/draw_points/test_images/lena.jpg" out_boxes
        # 必传：<输入图像> <输出文件夹>（$3 / $4）
        RUN_ARGS=("${3:?用法: ./build.sh run draw_points <输入图像> <输出文件夹>}"
                  "${4:?用法: ./build.sh run draw_points <输入图像> <输出文件夹>}")
        ;;
      mono_calibrator)
        RUN_BIN="$MONO_CALIBRATOR_BIN"
        setup_opencv_env
        # 例：./build.sh run mono_calibrator "src/opencv_demo/mono_calibrator/test_images/left"
        # 全部透传：<图像目录> [棋盘宽] [棋盘高] [格子mm] [畸变数]，
        # 一个不漏地交给 main.cpp（不传则用 main.cpp 内置默认值）
        RUN_ARGS=("${@:3}")
        ;;
      stereo_calibrator)
        RUN_BIN="$STEREO_CALIBRATOR_BIN"
        setup_opencv_env
        # 例：./build.sh run stereo_calibrator "src/opencv_demo/mono_calibrator/test_images"
        # 全部透传：<图像目录> [棋盘宽] [棋盘高] [格子mm] [畸变数]，
        # 一个不漏地交给 main.cpp（不传则用 main.cpp 内置默认值）
        RUN_ARGS=("${@:3}")
        ;;
      *)                                 # 默认 cross_compile_demo；$2 非目标名时整体当参数传下去
        RUN_BIN="$CROSS_BIN"
        RUN_ARGS=("${@:2}")
        ;;
    esac
    "$SRC_DIR/run-on-qemu.sh" "$RUN_BIN" "${RUN_ARGS[@]}"
    ;;
  test)
    configure_native && cmake --build "$NATIVE_DIR"
    configure_cross && cmake --build "$CROSS_DIR"
    echo "--- 原生 CTest ---"
    ctest --test-dir "$NATIVE_DIR"
    echo "--- cross CTest（qemu 伪板仿真） ---"
    ctest --test-dir "$CROSS_DIR"
    ;;
  clean)
    rm -rf "$NATIVE_DIR" "$CROSS_DIR"
    rm -rf "$NATIVE_INSTALL" "$CROSS_INSTALL"
    echo "✓ 已清理 build-*/ 和 install-*/"
    ;;
  *)
    echo "用法: $0 [native|cross|run|test|clean]"
    echo "      $0 run [cross_compile_demo|cuda_demo|fast_check_chessboard|draw_points|mono_calibrator|stereo_calibrator] [参数…]"
    echo "      $0 run draw_points <输入图像> <输出文件夹>"
    echo "      $0 run mono_calibrator <输入图像> <参数...>"
    echo "      $0 run stereo_calibrator <输入图像> <参数...>"
    exit 1
    ;;
esac

echo ""
echo "✓ 完成"