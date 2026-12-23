# 坐标变换演示：双目外参 R/T 的教学代码（纯数学，无依赖）
add_executable(transform_demo main.cpp)
target_compile_features(transform_demo PRIVATE cxx_std_14)

install(TARGETS transform_demo
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)