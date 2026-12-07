#pragma once

#include <string>
#include <vector>

#include <opencv2/opencv.hpp>

namespace stereo_calib
{
  class MonoCalibrator
  {
   public:
    MonoCalibrator();
    ~MonoCalibrator();

    int CalibrateCamera(const std::vector<cv::Mat> &images,
                        int board_width,
                        int board_height,
                        float square_size,
                        int num_dist_params,
                        cv::Mat &camera_matrix,
                        cv::Mat &dist_coeffs,
                        float &rms,
                        bool show_corners = false);

   private:
    std::vector<std::vector<cv::Point3f>> points_world_xyz_;
    std::vector<std::vector<cv::Point2f>> points_pixel_xy_;
    cv::Size image_size_;
  };
}  // namespace  stereo_calib
