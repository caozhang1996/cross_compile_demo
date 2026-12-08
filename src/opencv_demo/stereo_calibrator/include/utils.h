#pragma once

#include <opencv2/opencv.hpp>

namespace stereo_calib
{
  /**
   * 旋转矩阵转换成欧拉角
   */
  cv::Vec3f ConvertRotationMatrixToEulerAngles(const cv::Mat &R);

  /**
   * 判断位姿丰富性
   */
  int JudgePoseRichness(const std::vector<cv::Vec3d> &euler_angles,
                        double pose_diversity_angle_threshold);
}  // namespace stereo_calib