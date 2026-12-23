# cuda_demo — GPU 加速实验

← 返回 [根 README](../../README.md)

本目录放 CUDA 学习 demo（**只在交叉构建里启用**，产物是 aarch64 可执行文件 + 内嵌 sm_87 的 GPU 机器码）：

| 文件 | CMake target | 学什么 |
|---|---|---|
| [floatx.cu](floatx.cu) | `floatx_demo` | CUDA 内置向量类型 `float2/3/4` |
| [vec_add.cu](vec_add.cu) | `vec_add_demo` | 向量加法（五幕：探测 GPU → CPU 参考 → GPU 计算 → 校验/计时） |
| [rgb2gray.cu](rgb2gray.cu) | `rgb2gray_demo` | 图像灰度转换：内存布局、合并访问（4 个核对比 + CPU 参考校验） |

语法速查与新手坑位见 [CUDA_datasheet.md](CUDA_datasheet.md)。

## 编译链路："x86 的 nvcc 怎么编出 Orin 的 GPU 程序"

`nvcc` 只是**编译工具**——它跑在 x86 宿主上，产出的是"aarch64 可执行文件 + 内嵌 sm_87 的 GPU 机器码"。关键参数（从实际 `flags.make` 里抓的真实命令）：

```bash
/usr/local/cuda-12.2/bin/nvcc -ccbin aarch64-linux-gnu-g++ -Xcompiler -fPIC \
     -I/sysroot/usr/local/cuda-12.2/include -L/sysroot/usr/local/cuda-12.2/lib64 \
     --generate-code=arch=compute_87,code=[compute_87,sm_87] -std=c++17 -O3 main.cu
```

| 参数 | 作用 |
|---|---|
| `-ccbin aarch64-linux-gnu-g++` | .cu 的 **host 段**（CPU 侧代码）交给 aarch64 的 g++，否则默认抓宿主 x86 g++，产物直接不能上板 |
| `-I/-L /sysroot/usr/local/cuda-12.2/...` | 头文件与链接库取自**虚拟板子的目录**（那里面是 aarch64 的 CUDA 12.2） |
| `--generate-code=arch=compute_87,code=[compute_87,sm_87]` | 为 Orin 的 GPU（Ampere GA10B，计算能力 8.7）生成 SASS；来自 CMakeLists 的 `CUDA_ARCHITECTURES 87` |

这些参数在工程里的落点：toolchain 文件按 `SYSTEM_TAG` 的 if/elseif 分支选定 `CMAKE_CUDA_COMPILER` 和 `CMAKE_CUDA_FLAGS`（`orin-8.6.2` → CUDA 12.2）；`cuda_demo/CMakeLists.txt` 里 `set_target_properties(... PROPERTIES CUDA_ARCHITECTURES 87)` 定算力。同样一条 `./build.sh cross`，会附带编译并链接出这些 CUDA 目标。

## 为什么 native 构建没有 CUDA 目标

CUDA 只在 `if(CMAKE_CROSSCOMPILING)` 里 `enable_language(CUDA)` 启用，**native（x86、无 GPU）保持纯 C++、零 nvcc 依赖**（宿主上 nvcc 本就不在 PATH）。GPU 产物本来就是给板子造的——语义和实现一致。

## 怎么跑

`./build.sh cross` 一次产出 `install-cross/lib/cross_compile_demo/` 下的 `floatx_demo`、`vec_add_demo`、`rgb2gray_demo`。

- **伪板（qemu）**：直接调用运行脚本，例如
  ```bash
  ./run-on-qemu.sh install-cross/lib/cross_compile_demo/vec_add_demo
  ```
  （其它两个同理；注意 `build.sh` 里旧的 `run cuda_demo` 入口名已对不上拆分后的三个 target。）
- **真板（Orin）**：目标默认**静态链接** cudart（`readelf -d` 里没有 libcudart 依赖），拷贝单文件即可，运行时只依赖板上的系统库 + 驱动库 `libcuda.so.1`（板上自带）：
  ```bash
  scp install-cross/lib/cross_compile_demo/vec_add_demo 用户@<Orin板IP>:~/
  ssh 用户@<Orin板IP> './vec_add_demo'
  ```
- **无 GPU 的容器**：只能验证"编译—链接—产物架构"；`vec_add` 等在 `cudaGetDeviceCount` 返回 0 时会跳过 GPU 段、只跑 CPU 参考分支。真正的 GPU 计算要上 Orin 板（qemu 也不仿真 GPU）。