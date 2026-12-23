# ── OpenCV 系列子工程（只在交叉构建时由顶层 add_subdirectory 引入）──
# OpenCV 只装了 aarch64 交叉版（/opt/3rdparty/OpenCV），native(x86) 没这库，
# 所以跟 CUDA 一样只在交叉构建里启用。find_package 在这里做一次，子目录共用。
find_package(OpenCV REQUIRED)

add_subdirectory(fast_check_chessboard)
add_subdirectory(draw_points)
add_subdirectory(mono_calibrator)
add_subdirectory(stereo_calibrator)

# handeye_calibrator 目前是骨架（尚未实现/接入构建），待实现后再 add_subdirectory