cmake_minimum_required(VERSION 3.20)
# 语言声明只给 CXX：nvcc 不在 PATH 上，native 构建不该背 CUDA 依赖。
# CUDA 在下方 if(CMAKE_CROSSCOMPILING) 里按需点亮——cross 的 toolchain
# 文件已经把 CMAKE_CUDA_COMPILER 指好，那里才是编 .cu 的现场。
project(cross_compile_demo CXX)

# ── 演示用的小目标 ──────────────────────────────────────────
add_executable(${PROJECT_NAME} src/compile_demo/main.cpp)

# 把 CMake 知道的"目标架构"写进代码，让程序运行时自报家门。
target_compile_definitions(${PROJECT_NAME} PRIVATE
    TARGET_PROCESSOR="${CMAKE_SYSTEM_PROCESSOR}"
)

install(TARGETS ${PROJECT_NAME}
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

enable_testing()
add_test(NAME machine_check COMMAND ${PROJECT_NAME})

# ── 坐标变换演示：双目外参 R/T 的教学代码（纯数学，无依赖）───
# 造三个假坐标系(棋盘W/左相机A/右相机B)，用既有外参求 A→B 的相对变换，
# 并用"两条路线算同一个点"验证。见 transform_demo/main.cpp 顶部注释。
add_executable(transform_demo src/transform_demo/main.cpp)
target_compile_features(transform_demo PRIVATE cxx_std_14)

install(TARGETS transform_demo
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

# ── CUDA 实验目标：真正的 GPU 程序（src/cuda_demo/main.cu）───
# 只在交叉构建里使用 CUDA：GPU 产物是给板子的；native(x86、无 GPU) 保持
# 纯 C++，不引入 nvcc 依赖。
if(CMAKE_CROSSCOMPILING)
  enable_language(CUDA)   # toolchain 已指定编译器；这里真正注册这门语言

  # floatx CUDA 内置变量使用
  add_executable(floatx_demo src/cuda_demo/floatx.cu)
  set_target_properties(floatx_demo PROPERTIES CUDA_ARCHITECTURES 87)
  install(TARGETS floatx_demo
    RUNTIME DESTINATION lib/${PROJECT_NAME}
  )

  add_executable(vec_add_demo src/cuda_demo/vec_add.cu)

  # CUDA_ARCHITECTURES 决定 nvcc 的 -gencode = 编出哪种 GPU 能跑的机器码：
  #   "87" = sm_87 = Jetson Orin 的 GPU（Ampere GA10B，计算能力 8.7）。
  # 换板子/显卡时改成对应算力，如 "75"(Xavier) / "86"(RTX 30) / "90"(RTX 50)。
  set_target_properties(vec_add_demo PROPERTIES CUDA_ARCHITECTURES 87)

  install(TARGETS vec_add_demo
    RUNTIME DESTINATION lib/${PROJECT_NAME}
  )

  # 灰度转换演示（步骤②：内存布局 + 合并访问）
  add_executable(rgb2gray_demo src/cuda_demo/rgb2gray.cu)
  set_target_properties(rgb2gray_demo PROPERTIES CUDA_ARCHITECTURES 87)
  install(TARGETS rgb2gray_demo
    RUNTIME DESTINATION lib/${PROJECT_NAME}
  )

  # ── OpenCV 实验目标：棋盘格快速检测（非 GPU，纯 CPU 预处理用）─────
  # OpenCV 只装了 aarch64 交叉版（/opt/3rdparty/OpenCV），native(x86)
  # 没这库，所以跟 CUDA 一样只在交叉构建里启用。
  find_package(OpenCV REQUIRED)

  add_executable(fast_check_chessboard
    "src/opencv_demo/fast_check_chessboard/main.cpp"
  )
  target_compile_features(fast_check_chessboard PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
  target_include_directories(fast_check_chessboard PRIVATE ${OpenCV_INCLUDE_DIRS})
  target_link_libraries(fast_check_chessboard PRIVATE ${OpenCV_LIBS})

  # 画框程序
  add_executable(draw_points
    src/opencv_demo/draw_points/src/main.cpp
    src/opencv_demo/draw_points/src/prompt_box.cpp
  )

  target_compile_features(draw_points PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
  target_include_directories(draw_points PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/opencv_demo/draw_points/include)
  target_link_libraries(draw_points PRIVATE ${OpenCV_LIBS})

  install(TARGETS draw_points
    RUNTIME DESTINATION lib/${PROJECT_NAME}
  )

  # 标定单目内参
  add_executable(mono_calibrator
    src/opencv_demo/mono_calibrator/src/main.cpp
    src/opencv_demo/mono_calibrator/src/mono_calibrator.cpp
  )

  target_compile_features(mono_calibrator PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
  target_include_directories(mono_calibrator PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/opencv_demo/mono_calibrator/include)
  target_link_libraries(mono_calibrator PRIVATE ${OpenCV_LIBS})

  install(TARGETS mono_calibrator
    RUNTIME DESTINATION lib/${PROJECT_NAME}
  )

  # 标定双目外参
  add_executable(stereo_calibrator
    src/opencv_demo/stereo_calibrator/src/main.cpp
    src/opencv_demo/stereo_calibrator/src/mono_calibrator.cpp
    src/opencv_demo/stereo_calibrator/src/stereo_calibrator.cpp
    src/opencv_demo/stereo_calibrator/src/utils.cpp
  )

  target_compile_features(stereo_calibrator PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
  target_include_directories(stereo_calibrator PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/opencv_demo/stereo_calibrator/include)
  target_link_libraries(stereo_calibrator PRIVATE ${OpenCV_LIBS})

  install(TARGETS stereo_calibrator
    RUNTIME DESTINATION lib/${PROJECT_NAME}
  )

endif()