# 主目标 cross_compile_demo：自报编译架构 + 用 STL 验证交叉链路
add_executable(${PROJECT_NAME} main.cpp)

# 把 CMake 知道的"目标架构"写进代码，让程序运行时自报家门。
target_compile_definitions(${PROJECT_NAME} PRIVATE
    TARGET_PROCESSOR="${CMAKE_SYSTEM_PROCESSOR}"
)

install(TARGETS ${PROJECT_NAME}
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

add_test(NAME machine_check COMMAND ${PROJECT_NAME})