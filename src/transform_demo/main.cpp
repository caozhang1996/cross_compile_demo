// transform_demo/main.cpp
// 目标：双目外参 R/T 的坐标变换公式落成可跑的代码。
//
// 场景(全是编的假数据，只为了看公式怎么转)：
//   一块棋盘躺在世界原点，三个坐标系来描述它上面的点：
//     W   —— 棋盘自己的坐标系（原点在棋盘角上，z=0 平面）—— 已知，不用求
//     A   —— 左相机坐标系
//     B   —— 右相机坐标系
//   已知(假造)：W→A 的外参 (R1,t1)、W→B 的外参 (R2,t2)
//   要求：      A→B 的外参 (R,T)
//
// 公式：
//   X_L = R1·W + t1        棋盘点 W 在左相机系里的坐标
//   X_R = R2·W + t2        同一棋盘点 W 在右相机系里的坐标
//   X_R =  R·X_L + T       左相机系点再变换成右相机系点 ← 要解 R,T
//                          （R 旋转、T 平移；正是双目标定要输出的外参）
//
// 代入：X_R = R·(R1·W + t1) + T = (R·R1)·W + (R·t1 + T)
// 对比系数：R2 = R·R1 → R = R2·R1⁻¹（旋转矩阵的逆=转置）
//          t2 = R·t1 + T → T = t2 - R·t1
//
// 验证：对棋盘上同一个点 W，走两条路到右相机系——
//   直路：X_R = R2·W + t2
//   绕路：X_L = R1·W + t1 再  X_R' = R·X_L + T
//   两者应逐位相等（数值误差≈0），证明 R、T 求对了。

#include <cmath>
#include <cstdio>

// ── 最小的 3D 向量 / 3×3 矩阵 ──────────────────────────────
struct Vec3
{
  double x, y, z;
};

struct Mat3
{
  double m[3][3];  // m[行][列]
};

// 矩阵×向量：p = A·v
Vec3 MatVec(const Mat3 &A, const Vec3 &v)
{
  return {A.m[0][0] * v.x + A.m[0][1] * v.y + A.m[0][2] * v.z,
          A.m[1][0] * v.x + A.m[1][1] * v.y + A.m[1][2] * v.z,
          A.m[2][0] * v.x + A.m[2][1] * v.y + A.m[2][2] * v.z};
}

// 矩阵×矩阵：C = A·B
Mat3 MatMul(const Mat3 &A, const Mat3 &B)
{
  Mat3 C{};
  for (int i = 0; i < 3; ++i)
  {
    for (int j = 0; j < 3; ++j)
    {
      C.m[i][j] = 0;
      for (int k = 0; k < 3; ++k)
      {
        C.m[i][j] += A.m[i][k] * B.m[k][j];
      }
    }
  }

  return C;
}

// 转置：旋转矩阵的逆就是它的转置（R⁻¹ = Rᵀ）
Mat3 Transpose(const Mat3 &A)
{
  Mat3 T{};
  for (int i = 0; i < 3; ++i)
  {
    for (int j = 0; j < 3; ++j)
    {
      T.m[i][j] = A.m[j][i];
    }
  }

  return T;
}

// 绕 Z 轴旋转 θ 度的旋转矩阵（做假数据的"姿态"用）
Mat3 RotZ(double deg)
{
  double rad = deg * M_PI / 180.0;
  double c = std::cos(rad), s = std::sin(rad);
  // 层级：Mat3 { m[3][3] { 行0, 行1, 行2 } }，共三层
  return Mat3{{{c, -s, 0}, {s, c, 0}, {0, 0, 1}}};
}

// 刚性变换：p' = R·p + t（点先旋转再平移——第1课的坐标变换）
Vec3 Transform(const Mat3 &R, const Vec3 &t, const Vec3 &p)
{
  Vec3 r = MatVec(R, p);
  return {r.x + t.x, r.y + t.y, r.z + t.z};
}

// 打印一个变换
void PrintPose(const char *name, const Mat3 &R, const Vec3 &t)
{
  std::printf("%s: 旋转矩阵 R =\n", name);
  for (int i = 0; i < 3; ++i)
  {
    std::printf("  [ %7.4f  %7.4f  %7.4f ]\n", R.m[i][0], R.m[i][1], R.m[i][2]);
  }

  std::printf("    平移       t = (%6.2f, %6.2f, %6.2f)\n", t.x, t.y, t.z);
}

int main()
{
  // ── 1. 造假的坐标系关系 ────────────────────────────────────
  // 左相机 A：面向棋盘，就在棋盘正前方。姿态取"不转"(单位阵)，位于是 z=+1000mm
  Mat3 R1 = Mat3{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};  // W→A 旋转
  Vec3 t1 = {0, 0, 1000};                               // W→A 平移

  // 右相机 B：在左相机右边 60mm、往 Z 轴转 3°，前移到
  // z=+1000mm（假装基线那么回事）
  Mat3 R2 = RotZ(3.0);      // W→B 旋转
  Vec3 t2 = {60, 0, 1000};  // W→B 平移

  std::printf("── 假造的坐标系关系 ──\n");
  PrintPose("左相机外参 W→A (R1, t1)", R1, t1);
  PrintPose("右相机外参 W→B (R2, t2)", R2, t2);

  // ── 2. 用公式求 A→B 的相对变换 (R, T) ────────────────────
  //   R = R2 · R1⁻¹ = R2 · R1ᵀ
  //   T = t2 - R·t1
  Mat3 R = MatMul(R2, Transpose(R1));
  Vec3 T = {t2.x - (R.m[0][0] * t1.x + R.m[0][1] * t1.y + R.m[0][2] * t1.z),
            t2.y - (R.m[1][0] * t1.x + R.m[1][1] * t1.y + R.m[1][2] * t1.z),
            t2.z - (R.m[2][0] * t1.x + R.m[2][1] * t1.y + R.m[2][2] * t1.z)};

  std::printf("\n── 求出的 A→B 相对变换 ──\n");
  PrintPose("A→B (R, T)", R, T);
  std::printf("基线(两相机水平距离, T 的 x 分量) ≈ %.1f mm\n", T.x);

  // ── 3. 验证：同一个棋盘点走两条路，终点要重合 ──────────────
  std::printf("\n── 验证：棋盘点 W 经两条路线到右相机系 ──\n");
  const Vec3 world_pts[] = {{0, 0, 0}, {30, 0, 0}, {0, 30, 0}, {30, 30, 0}};

  double max_err = 0.0;
  for (int i = 0; i < 4; ++i)
  {
    const Vec3 &W = world_pts[i];

    // 直路：W →右相机，用已知的 (R2, t2)
    Vec3 X_R_direct = Transform(R2, t2, W);

    // 绕路：W →左相机 (R1,t1)，再 →右相机 (R,T)
    Vec3 X_L = Transform(R1, t1, W);
    Vec3 X_R_via = Transform(R, T, X_L);

    double err = std::fabs(X_R_direct.x - X_R_via.x) +
                 std::fabs(X_R_direct.y - X_R_via.y) +
                 std::fabs(X_R_direct.z - X_R_via.z);
    if (err > max_err) max_err = err;

    std::printf(
        "点 W=%-6s | 直路 (%.2f, %.2f, %.2f) | 绕路 (%.2f, %.2f, %.2f) | 差 "
        "%.2e\n",
        (i == 0   ? "(0,0,0)"
         : i == 1 ? "(30,0,0)"
         : i == 2 ? "(0,30,0)"
                  : "(30,30,0)"),
        X_R_direct.x, X_R_direct.y, X_R_direct.z, X_R_via.x, X_R_via.y,
        X_R_via.z, err);
  }

  std::printf("\n最大误差 = %.2e（≈0 说明 R、T 求对了）\n", max_err);
  return 0;
}