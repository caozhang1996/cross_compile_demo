# transform_demo — 双目外参 R/T 的坐标变换推导

← 返回 [根 README](../../README.md)

**它是什么**：把"双目外参 R/T 从哪来"的坐标变换公式落成可跑的纯 C++ 代码（**无任何第三方依赖**，native / cross 都能编）。用假造的坐标系关系演示：已知棋盘到两个相机的两个外参，求两相机之间的相对变换。

源码：[main.cpp](main.cpp)

## 场景与公式

```
W  —— 棋盘坐标系（原点在棋盘角上，z=0 平面，已知）
A  —— 左相机坐标系
B  —— 右相机坐标系

已知：W→A 的外参 (R1,t1)、W→B 的外参 (R2,t2)
要求：A→B 的相对外参 (R,T)

X_L = R1·W + t1
X_R = R2·W + t2
X_R = R·X_L + T      ← 要解的
  ⇒ R = R2·R1ᵀ
    T = t2 - R·t1      （旋转矩阵的逆 = 转置）
```

## 怎么验证

同一棋盘角点 W 走两条路到右相机系——

```
直路：X_R  = R2·W + t2
绕路：X_L  = R1·W + t1 ;  X_R' = R·X_L + T
```

两条路线结果应逐位相等（输出正对 `maximum error ≈ 0`）。

## 怎么跑

纯数学、无依赖，**native 直接能跑**（cross 也一样）：

```bash
./build.sh native      # 顺带会构建 transform_demo
./install-native/lib/cross_compile_demo/transform_demo
# 或直接： ./build-native/transform_demo
```

CMake target：`transform_demo`（`src/transform_demo/main.cpp`，cxx_std_14）。