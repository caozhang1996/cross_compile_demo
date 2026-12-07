#include "mono_calibrator.h"
#include <iostream>

namespace stereo_calib
{
  MonoCalibrator::MonoCalibrator()
  {
    points_world_xyz_.clear();
    points_pixel_xy_.clear();
    image_size_ = cv::Size();
  }

  MonoCalibrator::~MonoCalibrator() {}

  int MonoCalibrator::CalibrateCamera(const std::vector<cv::Mat> &images,
                                      int board_width,
                                      int board_height,
                                      float square_size,
                                      int num_dist_params,
                                      cv::Mat &camera_matrix,
                                      cv::Mat &dist_coeffs,
                                      float &rms,
                                      bool show_corners)
  {
    points_world_xyz_.clear();
    points_pixel_xy_.clear();
    image_size_ = cv::Size();

    std::vector<cv::Point3f> obj_pts;
    for (int y = 0; y < board_height; ++y)
    {
      for (int x = 0; x < board_width; ++x)
      {
        obj_pts.emplace_back(x * square_size, y * square_size, 0.0f);
      }
    }

    /**
     * OpenCV 的迭代终止条件：告诉"迭代求解算法"什么时候停下来——要么迭代了 100
     * 次,要么收敛到误差小于 1e-4,先到者为准
     *
     */
    cv::TermCriteria criteria(
        cv::TermCriteria::MAX_ITER + cv::TermCriteria::EPS, 100, 1e-4);
    for (const auto &img : images)
    {
      cv::Mat gray;
      if (img.channels() == 3)
      {
        cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
      }
      else
      {
        gray = img;
      }

      if (image_size_.empty())
      {
        image_size_ = cv::Size(gray.cols, gray.rows);
      }

      // 粗查找角点
      std::vector<cv::Point2f> corners;
      bool found = cv::findChessboardCorners(
          gray, cv::Size(board_width, board_height), corners);

      if (found)
      {
        /**
         * 把粗检角点精化到亚像素
         * gray: 输入灰度图
         * corners: 输入为粗坐标，输出为精化后的坐标(原地更新)
         * cv::Size(9, 9): 搜索窗口半宽，即一个角点看多大区域
         * cv::Size(-1, -1): 零区(中心死区)，这次表示"不设"
         *  它定义窗口中心一个"不作数"的方形区域(以角点为中心的 zeroZone)。设(z,
         z) 会让中心 z×z
         区域内的像素在计算梯度时被忽略——避免角点本身的极值干扰邻域统计。
         *  传 (-1, -1)
         表示"不开这个死区",整个窗口都参与计算。棋盘格角点很干净,不需要屏蔽中心,所以用
         -1 关闭。如果图里角点处有噪声、污点,才考虑开一个小的零区把它抠掉。
         * criteria: 迭代停止条件
         */
        cv::cornerSubPix(gray, corners, cv::Size(9, 9), cv::Size(-1, -1),
                         criteria);
        points_world_xyz_.push_back(obj_pts);
        points_pixel_xy_.push_back(corners);

        if (show_corners)
        {
          cv::drawChessboardCorners(img, cv::Size(board_width, board_height),
                                    corners, found);
          cv::namedWindow("Corners", cv::WINDOW_NORMAL);
          cv::imshow("Corners", img);
          cv::waitKey(300);
        }
      }
      else
      {
        std::cerr << "Found no corners in image" << std::endl;
      }
    }

    if (points_world_xyz_.size() < 3)
    {
      std::cerr << "有效图像不足（至少需要3张）" << std::endl;
      return -1;
    }

    int flags = 0;
    switch (num_dist_params)
    {
      case 5:
        flags = 0;
        break;
      case 8:
        flags = cv::CALIB_RATIONAL_MODEL;
        break;
      case 14:
        flags = cv::CALIB_RATIONAL_MODEL | cv::CALIB_THIN_PRISM_MODEL |
                cv::CALIB_TILTED_MODEL;
        break;
      default:
        std::cerr << "未知的畸变模型,只有5、8、14参数模型" << std::endl;
        return -1;
    }

    std::vector<cv::Mat> rvecs, tvecs;
    rms = cv::calibrateCamera(points_world_xyz_, points_pixel_xy_, image_size_,
                              camera_matrix, dist_coeffs, rvecs, tvecs, flags);
    std::cout << "单目重投影误差: " << rms << std::endl;

    return 0;
  }
}  // namespace stereo_calib
