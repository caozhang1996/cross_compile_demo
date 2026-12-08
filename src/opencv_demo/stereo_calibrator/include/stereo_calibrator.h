#pragma once

#include <vector>

#include <opencv2/opencv.hpp>

namespace stereo_calib
{
  class StereoCalibrator
  {
   public:
    int CalibrateStereo(const std::vector<cv::Mat> &left_images,
                        const std::vector<cv::Mat> &right_images);

    // int ValidateStereo(const std::vector<cv::Mat> &left_images,
    //                    const std::vector<cv::Mat> &right_images,
    //                    const std::string &save_dir,
    //                    bool b_with_mask = false);

   private:
    void ConvertImageToGray(const cv::Mat &image, cv::Mat &gray);

    bool LoadImagePoints(const std::vector<cv::Mat> &left_images,
                         const std::vector<cv::Mat> &right_images);

    int CalibMonoCamsByData(cv::Mat &mtx1,
                            cv::Mat &dist1,
                            cv::Mat &mtx2,
                            cv::Mat &dist2,
                            const std::vector<cv::Mat> &left_images,
                            const std::vector<cv::Mat> &right_images);

    int StereoCalibrate(
        const std::vector<std::vector<cv::Point3f>> &objectPoints,
        const std::vector<std::vector<cv::Point2f>> &imagePoints1,
        const std::vector<std::vector<cv::Point2f>> &imagePoints2,
        const cv::Mat &cameraMatrix1,
        const cv::Mat &distCoeffs1,
        const cv::Mat &cameraMatrix2,
        const cv::Mat &distCoeffs2,
        const cv::Size &imageSize,
        // 输出参数
        cv::Mat &K1,
        cv::Mat &D1,
        cv::Mat &K2,
        cv::Mat &D2,
        cv::Mat &R,
        cv::Mat &T,
        cv::Mat &E,
        cv::Mat &F,
        double &rms,
        int flags,
        const cv::TermCriteria &criteria);

   private:
    std::vector<std::vector<cv::Point3f>> points_world_xyz_;
    std::vector<std::vector<cv::Point2f>> left_points_pixel_xy_;
    std::vector<std::vector<cv::Point2f>> right_points_pixel_xy_;

    cv::Size image_size_ = cv::Size();
    int num_dist_params_ = 8;
    int board_width_ = 11;
    int board_height_ = 8;
    float board_len_ = 30.0;  // unit: mm
    float rms_threshold_ = 0.4;

    double pose_diversity_angle_threshold_ = 20.0;
  };
}  // namespace stereo_calib