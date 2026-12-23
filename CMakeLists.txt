cmake_minimum_required(VERSION 3.20)
# 语言声明只给 CXX：nvcc 不在 PATH 上，native 构建不该背 CUDA 依赖。
# CUDA 在下方 if(CMAKE_CROSSCOMPILING) 里按需点亮——cross 的 toolchain
# 文件已经把 CMAKE_CUDA_COMPILER 指好，那里才是编 .cu 的现场。
project(cross_compile_demo CXX)

# 工程级 CTest 入口；具体 add_test 在各子工程 CMakeLists 里
enable_testing()

# ── C++ / 数学类子工程（native 与 cross 都构建）──────────────
add_subdirectory(src/compile_demo)
add_subdirectory(src/transform_demo)

# ── CUDA / OpenCV 子工程：只在交叉构建里启用 ─────────────────
#   CUDA：GPU 产物是给板子的；native(x86、无 GPU) 保持纯 C++、零 nvcc 依赖。
#   OpenCV：只装了 aarch64 交叉版（/opt/3rdparty/OpenCV），native(x86) 没这库。
if(CMAKE_CROSSCOMPILING)
  # enable_language 必须在 add_subdirectory 之前，顶层调用最稳
  enable_language(CUDA)   # toolchain 已指定编译器；这里真正注册这门语言

  add_subdirectory(src/cuda_demo)
  add_subdirectory(src/opencv_demo)
endif()