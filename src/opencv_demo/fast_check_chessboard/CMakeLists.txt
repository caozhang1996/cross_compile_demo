# OpenCV 棋盘格快速检测（标定预检）
add_executable(fast_check_chessboard main.cpp)
target_compile_features(fast_check_chessboard PRIVATE cxx_std_17)  # main.cpp 用了 std::filesystem
target_include_directories(fast_check_chessboard PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(fast_check_chessboard PRIVATE ${OpenCV_LIBS})

install(TARGETS fast_check_chessboard
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)