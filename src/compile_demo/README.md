# compile_demo

← 返回 [根 README](../../README.md)

整个工程的 **CPU 主入口**（CMake target：`cross_compile_demo`）：一个纯 C++ 的"
交叉编译自检"程序——证明「工具链 → 目标架构 → 目标侧 C++ 标准库链路」是通的。

源码：[main.cpp](main.cpp)

## 它打印什么

| 输出 | 来源 | 说明 |
|---|---|---|
| `CMake 传入的目标架构` | `TARGET_PROCESSOR`（CMakeLists 用 `target_compile_definitions` 注入） | 即 `CMAKE_SYSTEM_PROCESSOR` |
| `编译器宏推断的架构` | `#if defined(__aarch64__)` 等预定义宏 | 与上一行对照，一致则说明 toolchain 生效 |
| `sizeof(void*)` | 编译期常量 | aarch64 下为 8 |
| `vector 元素总数` / `atomic 累加结果` | STL / `<atomic>` | 证明目标侧 C++ 标准库可用 |
| `C++ 语言标准` | `__cplusplus` | — |

## 怎么跑

```bash
./build.sh native   # 原生 x86_64：编译 + 安装 + 直接运行
./build.sh cross    # 交叉 aarch64：产物在 install-cross/lib/cross_compile_demo/
./build.sh run      # qemu-aarch64 伪板运行 cross 产物（默认就是本程序）
```

CMake 目标名沿用 `project()` 名：`cross_compile_demo`（`add_executable(${PROJECT_NAME} src/compile_demo/main.cpp)`）。
`build.sh` 里的 `NATIVE_BIN` / `CROSS_BIN` 指向它。