# draw_points — 把"期望摆放位置"画到图上

← 返回 [根 README](../../../README.md)

**它是什么**：在一张图像上画出**棋盘格期望摆放位置**的绿色引导框（PromptBox）——提示"棋盘在画面里应该摆在哪、大致什么姿态",让拍摄者照着框把棋盘摆正再拍。它和 [fast_check_chessboard](../fast_check_chessboard/README.md) 是同一流程的两端：`draw_points` 管"拍之前把板摆哪"（画期望位置），`fast_check_chessboard` 管"拍之后棋盘在哪"（检测有没有棋盘）。这个 demo 的学习点是 **C++ 静态数据表 + `std::map` 组合键 + 命令行参数交给 qemu 伪板**。

源码布局：

```
draw_points/
├── include/
│   ├── common.h              # CameraType/PictureType 枚举、ChessboardPose/PointUsingRatio 结构
│   ├── prompt_box.h          # PromptBox 类声明（组合键→位姿表）
│   └── corners_{sensing,gemini}.h  # 位姿常量表：比例坐标（不含像素）
├── src/
│   ├── main.cpp              # 读图像→遍历位姿→逐张画框保存
│   └── prompt_box.cpp        # PromptBox 实现
└── test_images/lena.jpg
```

## 设计：比例坐标，不关心里面像素是多少

位姿数据存在头文件常量表里（[corners_sensing.h](include/corners_sensing.h)、[corners_gemini.h](include/corners_gemini.h)）：

```cpp
struct PointUsingRatio { float u_ratio, v_ratio; };   // 0~1 归一化坐标
struct ChessboardPose { int index; PointUsingRatio points[4]; };  // 四个角
```

- **存的是比例不是像素** → 同一份数据适配任意分辨率，画框时才乘 `(w, h)` 转像素（[prompt_box.cpp](src/prompt_box.cpp) 的 `round(p.u_ratio * w)`）
- **每张表两个数组**：`*CalibPoses`（18 个位姿）和 `*ValiPoses`（5 个位姿）
- **[prompt_box.h](include/prompt_box.h) 用组合键查表**：`std::map<std::pair<CameraType, PictureType>, std::vector<ChessboardPose>>`——"哪台相机 × 哪类图" 对应一组位姿

## 一个值得留意的小设计：数据表为什么是 C 数组

位姿常量写在头文件里用的是 **C 数组 + 命名空间级 `static const`**，而不是 `static const std::vector`。原因是两种初始化的性质不同：

- C 数组是**静态初始化**——编译期就躺进只读数据段，程序里任何时刻读它都安全
- `static const std::vector=...` 是**动态初始化**——运行时才执行构造函数（堆分配），而全局对象跨 TU 的初始化顺序是**未定义**的（"静态初始化顺序混乱"），头文件被多个 .cpp 包含时容易踩雷

所以"静态只读数据表用 C 数组"是推荐做法；真想用 vector 会放进函数局部 static（延迟到首次调用才构造）。改成模板 `toVec(const T(&arr)[N])` 承接数组长度即可喂给构造函数（`std::begin/end` 需要数组长度才能算出 `end`）。

## 怎么跑

```bash
./build.sh cross                                        # 编译 + 安装
./build.sh run draw_points <输入图像> <输出文件夹>
# 例：
./build.sh run draw_points src/opencv_demo/draw_points/test_images/lena.jpg out_boxes
# → 生成 out_boxes/draw_box_00.png, draw_box_01.png, … （画到哪个位姿没有为止）
```

> build.sh 的 `run draw_points` 会像 fast_check 一样自动设 `LD_LIBRARY_PATH`（OpenCV 库）和 `QEMU_LD_PREFIX=/sysroot`（系统库），所以 OpenCV 的依赖清单和 [fast_check_chessboard / 依赖清单](../fast_check_chessboard/README.md) 完全一致，不再重述。

## 一个值得留意的运行细节：相对路径的基准是 CWD

`cv::imwrite("out_boxes/x.png")` 这类相对路径，**以进程当前工作目录（CWD）为基准，与可执行程序所在位置无关**。所以通过 `./build.sh run draw_points ...` 时，输出落在你启动 build.sh 的那个目录下（通常就是工程根）。如果想输出到指定目录，把输出文件夹参数传完整路径即可，程序内用 `fs::path(out_dir) / filename` 拼接（平台无关）。