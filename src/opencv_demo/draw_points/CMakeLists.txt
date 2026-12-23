# 画框程序：读图像 → 遍历位姿 → 逐张画框保存
add_executable(draw_points
  src/main.cpp
  src/prompt_box.cpp
)

target_compile_features(draw_points PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
target_include_directories(draw_points PRIVATE
  ${OpenCV_INCLUDE_DIRS}
  ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(draw_points PRIVATE ${OpenCV_LIBS})

install(TARGETS draw_points
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)