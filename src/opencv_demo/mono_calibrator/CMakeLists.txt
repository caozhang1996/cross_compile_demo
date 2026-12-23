# 单目相机内参标定（张正友法：K/D/RMS）
add_executable(mono_calibrator
  src/main.cpp
  src/mono_calibrator.cpp
)

target_compile_features(mono_calibrator PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
target_include_directories(mono_calibrator PRIVATE
  ${OpenCV_INCLUDE_DIRS}
  ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(mono_calibrator PRIVATE ${OpenCV_LIBS})

install(TARGETS mono_calibrator
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)