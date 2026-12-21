#include "utils.h"

namespace stereo_calib
{
  // 你站在相机后方，看向镜头前方（+Z 指向物体）
  // 相机坐标系示例图如下（右手坐标系）
  //           +Z（向前，指向画面里的物体）
  //            ↗
  //           /
  //          /
  // O ──────→ +X（向右，画面水平右）
  // |
  // |
  // ↓
  // +Y（向下，画面竖直往下）
  //
  // pitch(绕 X): 相机看高处(抬头)还是看低处(低头)
  // yaw(绕 Y): 相机向左/向右转
  // roll(绕Z): 相机绕自己"看向的方向"(光轴)

  // 三个基础旋转矩阵(绕单轴):
  // 绕 X 轴转 α (x 分量不动, y/z 平面转):
  // Rx(α) = | 1    0     0   |
  //         | 0   cosα  −sinα |
  //         | 0   sinα   cosα |
  // 对应相机坐标系: 绕 X(pitch) = 低头抬头, 旋转发生在 Y-Z 平面(上下平面)。

  // 绕 Y 轴转 β (y 分量不动, x/z 平面转):
  // Ry(β) = | cosβ   0   sinβ |
  //         | 0      1    0   |
  //         | −sinβ  0   cosβ |
  // 对应相机坐标系: 绕 Y(yaw) = 左右转身, 旋转发生在 X-Z 平面(水平面)。

  // 绕 Z 轴转 γ (z 不动, x/y 平面转):
  // Rz(γ) = | cosγ  −sinγ  0 |
  //         | sinγ   cosγ  0 |
  //         | 0      0     1 |
  // 对应相机坐标系: 绕 Z(roll)= 绕光轴转圈,旋转发生在 X-Y 平面。

  // R = Rz(γ) · Ry(β) · Rx(α)(先绕 X,再绕 Y, 最后绕 Z, 这是最常见的顺序):
  // R = | cosγcosβ    −sinγcosα + cosγsinβsinα    sinγsinα + cosγsinβcosα |
  //     | sinγcosβ    cosγcosα + sinγsinβsinα    −cosγsinα + sinγsinβcosα |
  //     | −sinβ              cosβsinα                    cosβcosα         |

  cv::Vec3f ConvertRotationMatrixToEulerAngles(const cv::Mat &R)
  {
    // 从旋转矩阵计算欧拉角 (XYZ顺序)
    // R(0,0) = cosγcosβ, R(1,0) = sinγcosβ, 平方和:
    // cos²γcos²β + sin²γcos²β = cos²β(cos²γ+sin²γ) = cos²β
    // → sy = |cosβ|
    // 它是一切的分母, 是用来"消去
    // cosβ"的那个公共因子(同时也是奇异检测: cosβ = 0 就退化)。
    float sy = sqrt(R.at<double>(0, 0) * R.at<double>(0, 0) +
                    R.at<double>(1, 0) * R.at<double>(1, 0));
    bool singular = sy < 1e-6;

    float x, y, z;
    if (!singular)
    {
      x = atan2(R.at<double>(2, 1), R.at<double>(2, 2));
      y = atan2(-R.at<double>(2, 0), sy);  // 负号抵消掉 −sinβ 的负号
      z = atan2(R.at<double>(1, 0), R.at<double>(0, 0));
    }
    else
    {
      // 该奇异分支在防什么
      // bool singular = sy < 1e-6;   // sy = |cosβ| ≈ 0 → β = ±90°
      // β = 90° 时 cosβ = 0:
      // R(2,1) = cosβ·sinα = 0     R(2,2) = cosβ·cosα = 0    ← 变成 0/0，无法比
      // R(1,0) = sinγ·cosβ = 0     R(0,0) = cosγ·cosβ = 0    ← 同样 0/0
      // 除数为 0,两个 atan2 全废; 而且物理上 α 和 γ
      // 会变成同一个旋转(万向锁),无法分开。

      // 所以代码换一对"不含 cosβ"的数据:
      x = atan2(-R.at<double>(1, 2), R.at<double>(1, 1));
      y = atan2(-R.at<double>(2, 0), sy);
      z = 0;
    }

    // 转换为度数
    cv::Vec3f angle(x * 180.0 / CV_PI, y * 180.0 / CV_PI, z * 180.0 / CV_PI);

    std::printf(
        "相对旋转矩阵R对应的欧拉角: roll=%.2f°, pitch=%.2f°, yaw=%.2f°\n",
        angle[2], angle[0], angle[1]);
    return angle;
  }

  int JudgePoseRichness(const std::vector<cv::Vec3d> &euler_angles,
                        double pose_diversity_angle_threshold)
  {
    double minX = std::numeric_limits<double>::max(),
           maxX = std::numeric_limits<double>::lowest();
    double minY = std::numeric_limits<double>::max(),
           maxY = std::numeric_limits<double>::lowest();
    double minZ = std::numeric_limits<double>::max(),
           maxZ = std::numeric_limits<double>::lowest();

    for (const auto &angle : euler_angles)
    {
      minX = std::min(minX, angle[0]);
      maxX = std::max(maxX, angle[0]);
      minY = std::min(minY, angle[1]);
      maxY = std::max(maxY, angle[1]);
      minZ = std::min(minZ, angle[2]);
      maxZ = std::max(maxZ, angle[2]);
    }

    std::printf(
        "姿态角度范围（单位：度）: pitch: %f -> %f, yaw: %f -> %f, roll: %f "
        "-> %f\n",
        minX, maxX, minY, maxY, minZ, maxZ);

    double pitch_range = (maxX - minX);
    double yaw_range = (maxY - minY);
    double roll_range = (maxZ - minZ);

    if (pitch_range < pose_diversity_angle_threshold)
    {
      std::printf("位姿俯仰角范围偏小(<= %f)，建议增加俯仰角变化\n",
                  pose_diversity_angle_threshold);
    }

    if (yaw_range < pose_diversity_angle_threshold)
    {
      std::printf("位姿偏航角范围偏小(<= %f)，建议增加偏航角变化\n",
                  pose_diversity_angle_threshold);
    }

    if (roll_range < pose_diversity_angle_threshold)
    {
      std::printf("位姿翻滚角范围偏小(<= %f)，建议增加翻滚角变化\n",
                  pose_diversity_angle_threshold);
    }

    // 三个角度之和相加小于阈值，防止标定板整体没有什么变化
    if ((pitch_range + yaw_range + roll_range) < pose_diversity_angle_threshold)
    {
      std::printf(
          "位姿多样性不足,(rpy三个角度变化之和) <= %f,建议增加位姿变化\n",
          pose_diversity_angle_threshold);
      return -1;
    }

    // 这一层防止 yaw /roll 在大幅度变化但 pitch 没怎么变化
    // 为了防止平面标定的退化:
    // 棋盘平面与像平面平行时,焦距和距离纠缠在一起,解不出来。
    if (pitch_range < (pose_diversity_angle_threshold / 2.0))
    {
      std::printf("位姿俯仰角变化偏小(<= %f)，建议增加俯仰角变化\n",
                  pose_diversity_angle_threshold / 2.0);
      return -1;
    }

    return 0;
  }

  std::string ConvertMatToString(const cv::Mat &mat)
  {
    std::stringstream ss;
    ss << cv::format(mat, cv::Formatter::FMT_DEFAULT);
    return ss.str();
  }
}  // namespace stereo_calib