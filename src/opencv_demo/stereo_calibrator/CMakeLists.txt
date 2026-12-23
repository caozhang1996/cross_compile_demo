# 双目相机标定：单目内参 → stereoCalibrate → R/T/E/F + 立体校正
add_executable(stereo_calibrator
  src/main.cpp
  src/mono_calibrator.cpp
  src/stereo_calibrator.cpp
  src/utils.cpp
)

target_compile_features(stereo_calibrator PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
target_include_directories(stereo_calibrator PRIVATE
  ${OpenCV_INCLUDE_DIRS}
  ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(stereo_calibrator PRIVATE ${OpenCV_LIBS})

install(TARGETS stereo_calibrator
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)