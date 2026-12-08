#include "utils.h"

namespace stereo_calib
{
  // 你站在相机后方，看向镜头前方（+Z 指向物体）
  // 相机坐标系示例图如下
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

  cv::Vec3f ConvertRotationMatrixToEulerAngles(const cv::Mat &R)
  {
    // 从旋转矩阵计算欧拉角 (XYZ顺序)
    float sy = sqrt(R.at<double>(0, 0) * R.at<double>(0, 0) +
                    R.at<double>(1, 0) * R.at<double>(1, 0));
    bool singular = sy < 1e-6;

    float x, y, z;
    if (!singular)
    {
      x = atan2(R.at<double>(2, 1), R.at<double>(2, 2));
      y = atan2(-R.at<double>(2, 0), sy);
      z = atan2(R.at<double>(1, 0), R.at<double>(0, 0));
    }
    else
    {
      x = atan2(-R.at<double>(1, 2), R.at<double>(1, 1));
      y = atan2(-R.at<double>(2, 0), sy);
      z = 0;
    }

    // 转换为度数
    cv::Vec3f angle(x * 180.0 / CV_PI, y * 180.0 / CV_PI, z * 180.0 / CV_PI);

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
}  // namespace stereo_calib