#include "stereo_calibrator.h"

#include <stdio.h>

#include "mono_calibrator.h"
#include "utils.h"

namespace stereo_calib
{
  int StereoCalibrator::CalibrateStereo(
      const std::vector<cv::Mat> &left_images,
      const std::vector<cv::Mat> &right_images)
  {
    bool points_status = LoadImagePoints(left_images, right_images);
    if (!points_status)
    {
      return -1;
    }

    // Obtain mono camera parameters
    int status = 0;
    cv::Mat mtx1, dist1;
    cv::Mat mtx2, dist2;

    status = CalibMonoCamsByData(mtx1, dist1, mtx2, dist2, left_images,
                                 right_images);

    int flags = cv::CALIB_RATIONAL_MODEL;
    switch (num_dist_params_)
    {
      case 0:
        flags = cv::CALIB_FIX_INTRINSIC | cv::CALIB_RATIONAL_MODEL;
        break;
      case 5:
        flags = cv::CALIB_USE_INTRINSIC_GUESS;
        break;
      case 8:
        flags = cv::CALIB_RATIONAL_MODEL;
        break;
      case 14:
        flags = cv::CALIB_USE_INTRINSIC_GUESS | cv::CALIB_RATIONAL_MODEL |
                cv::CALIB_THIN_PRISM_MODEL | cv::CALIB_TILTED_MODEL;
        break;
      default:
        std::cerr << "未知的畸变模型,只有5、8、14参数模型" << std::endl;
    }
    std::printf("num_dist_params_: %d\n", num_dist_params_);

    cv::TermCriteria criteria(
        cv::TermCriteria::EPS + cv::TermCriteria::MAX_ITER, 100, 1e-5);
    cv::Mat K1, D1, K2, D2, R, T, E, F;
    double rms;

    status = StereoCalibrate(points_world_xyz_, left_points_pixel_xy_,
                             right_points_pixel_xy_, mtx1, dist1, mtx2, dist2,
                             image_size_, K1, D1, K2, D2, R, T, E, F, rms,
                             flags, criteria);

    std::printf("stereo rms: %f\n", rms);
    if (rms > rms_threshold_)
    {
      std::printf("The rms of stereo calibration is over %.2f\n",
                  rms_threshold_);
      return -1;
    }

    // 打印两相机之间的平移向量 T（单位 mm）
    // T 是 stereoCalibrate 输出的 3×1 向量：从左相机光心指向右相机光心
    // T.at<double>(0,0) 即基线 baseline——两相机沿 X 方向的距离（工程参考 60mm）
    std::printf("relative translation T (mm): tx=%.3f  ty=%.3f  tz=%.3f\n",
                T.at<double>(0, 0), T.at<double>(1, 0), T.at<double>(2, 0));

    // cv::stereoRectify: 算"把相机掰正"
    // 它在干什么:
    // 真实的两台相机,朝向不平行(R)、位置也不完全水平(T)。它计算出把左右相机都拧成"理想双目"所需的全部数学量。
    // 类比: 拍照遇到相框挂歪了, stereoRectify
    // 告诉你"左边该逆时针转几度、右边该顺时针转几度, 才能挂正"。
    // 它只出"该扭多少"的方案, 不具体执行该方案。
    // 输出:

    // 输出	     是什么	                         通俗说法
    // R1	左相机的"校正旋转"	             左相机该转多少才能面对正
    // R2	右相机的"校正旋转"	             右相机该转多少才能和 R1 平行、行对齐
    // P1	左相机新坐标系下的投影矩阵 (3×4) 	 掰正之后,3D点怎么变成左图的像素
    // P2	右相机新坐标系下的投影矩阵	       掰正之后,3D点怎么变成右图的像素
    // Q	视差→深度的变换矩阵 (4×4)         后面算深度、点云全靠它
    // P1 它直接装的是校正后主点和焦距
    cv::Mat R1, R2, P1, P2, Q;
    cv::Rect roi_left, roi_right;
    cv::stereoRectify(K1, D1, K2, D2, image_size_, R, T, R1, R2, P1, P2, Q,
                      cv::CALIB_ZERO_DISPARITY, alpha_stereo_rectify_,
                      image_size_, &roi_left, &roi_right);
    std::printf("P1:%s\n", ConvertMatToString(P1).c_str());
    std::printf("P2:%s\n", ConvertMatToString(P2).c_str());

    // cv::initUndistortRectifyMap: 把"掰"的动作预制成查表
    // 它做了什么数学(这段是真正的核心): 对每个输出像素 (u,v):

    // 1、反投影: 用新投影矩阵 P 的逆,把像素 (u,v) 反算成"相机新坐标系里的一个
    // 3D 点"——这一步把"图像坐标"变回"3D 坐标"。

    // 2、回到原相机: 这个 3D 点是在"掰正后的坐标系"里的, 得先乘
    // R1（校正旋转的逆）把它放回"原来歪着的老相机坐标系"。

    // 3、投影回原图 : 用老内参 K1 和畸变 D1, 把 3D
    // 点投回原始畸变图像,得到原图采样坐标 (x', y')。

    // 4、把 (x', y') 存进表里。

    // 补充说明：
    // map_lx(u,v) = "输出图像里坐标 (u,v) 这个像素,应该从原图的第几列（x）取"
    // map_ly(u,v) = "输出图像里坐标 (u,v) 这个像素,应该从原图的第几行（y）取"
    cv::Mat map_lx, map_ly;
    cv::Mat map_rx, map_ry;
    cv::initUndistortRectifyMap(K1, D1, R1, P1, image_size_, CV_32FC1, map_lx,
                                map_ly);

    cv::initUndistortRectifyMap(K2, D2, R2, P2, image_size_, CV_32FC1, map_rx,
                                map_ry);

    bool is_ok = ValidateParams(K1, K2, P1, T, image_size_);
    if (!is_ok)
    {
      std::printf("参数校验没通过, 标定失败\n");
      return -1;
    }

    // if (save_dir != "")
    // {
    //   std::string yml_path = save_dir + "/stereo_cam.yml";

    //   SaveStereoParams(yml_path, K1, D1, K2, D2, R, T, E, F, R1, R2, P1, P2,
    //   Q,
    //                    rms, image_size_, alpha_stereo_rectify_,
    //                    GetCurrentDateTime(), USTEREO_CALIB_VERSION);

    //   std::string json_path = save_dir + "/stereo_params.json";
    //   ConvertStereoYmlToJson(yml_path, json_path);
    // }

    // OutputStereoPairs(left_images, right_images, map_lx, map_ly, map_rx,
    // map_ry,
    //                   output_stereo_pairs_);

    // // 使用计算出的欧拉角
    // EulerAngles angles = RotMatrixToEuler(R);
    // LOG_F( "相对旋转矩阵R对应的欧拉角: roll=%.2f°, pitch=%.2f°,
    // yaw=%.2f°",
    //       angles.roll, angles.pitch, angles.yaw);

    // LOG_F( "标定通过");
    return 0;
  }

  void StereoCalibrator::ConvertImageToGray(const cv::Mat &image, cv::Mat &gray)
  {
    if (3 == image.channels())
    {
      cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    }
    else
    {
      gray = image;
    }
  }

  bool StereoCalibrator::LoadImagePoints(
      const std::vector<cv::Mat> &left_images,
      const std::vector<cv::Mat> &right_images)
  {
    cv::TermCriteria criteria(
        cv::TermCriteria::MAX_ITER + cv::TermCriteria::EPS, 100, 10e-4);

    std::vector<cv::Point3f> point_world_xyz;
    for (int y = 0; y < board_height_; ++y)
    {
      for (int x = 0; x < board_width_; ++x)
      {
        point_world_xyz.emplace_back(x * board_len_,  // x
                                     y * board_len_,  // y
                                     0.0f  // z（棋盘格在平面z=0）
        );
      }
    }

    if (left_images.size() != right_images.size())
    {
      std::printf("left image and right image size not equal: %zu vs %zu\n",
                  left_images.size(), right_images.size());
      cv::Size pattern_size(board_width_, board_height_);
      return false;
    }

    int num_image_pairs = static_cast<int>(left_images.size());
    std::printf("num_image_pairs: %d\n", num_image_pairs);

    for (int i = 0; i < num_image_pairs; ++i)
    {
      const cv::Mat &left = left_images[i];
      const cv::Mat &right = right_images[i];

      cv::Mat gray_left;
      ConvertImageToGray(left, gray_left);

      cv::Mat gray_right;
      ConvertImageToGray(right, gray_right);

      if (image_size_.empty())
      {
        image_size_ = gray_right.size();
      }

      std::vector<cv::Point2f> corners_left, corners_right;
      bool ret_left = cv::findChessboardCorners(
          gray_left, cv::Size(board_width_, board_height_), corners_left,
          cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_FILTER_QUADS);
      bool ret_right = cv::findChessboardCorners(
          gray_right, cv::Size(board_width_, board_height_), corners_right,
          cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_FILTER_QUADS);

      if (ret_left && ret_right)
      {
        cv::cornerSubPix(gray_left, corners_left, cv::Size(9, 9),
                         cv::Size(-1, -1), criteria);
        cv::cornerSubPix(gray_right, corners_right, cv::Size(9, 9),
                         cv::Size(-1, -1), criteria);

        points_world_xyz_.push_back(point_world_xyz);
        left_points_pixel_xy_.push_back(corners_left);
        right_points_pixel_xy_.push_back(corners_right);
      }
      else
      {
        std::printf("Chessboard couldn't detected in pair(%d)\n", i);
      }
    }

    return true;
  }

  int StereoCalibrator::CalibMonoCamsByData(
      cv::Mat &mtx1,
      cv::Mat &dist1,
      cv::Mat &mtx2,
      cv::Mat &dist2,
      const std::vector<cv::Mat> &left_images,
      const std::vector<cv::Mat> &right_images)
  {
    MonoCalibrator mono_calibrator;

    // Calibrate left camera
    float rms1;
    int status1 = mono_calibrator.CalibrateCamera(
        left_images, board_width_, board_height_, board_len_, num_dist_params_,
        mtx1, dist1, rms1, false);
    std::printf("left rms: %f\n", rms1);

    // Calibrate right camera
    float rms2;
    int status2 = mono_calibrator.CalibrateCamera(
        right_images, board_width_, board_height_, board_len_, num_dist_params_,
        mtx2, dist2, rms2, false);
    std::printf("right rms: %f\n", rms2);

    if (-1 == status1 || -1 == status2)
    {
      return -1;
    }

    return 0;
  }

  int StereoCalibrator::StereoCalibrate(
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
      const cv::TermCriteria &criteria)
  {
    K1 = cameraMatrix1.clone();
    D1 = distCoeffs1.clone();
    K2 = cameraMatrix2.clone();
    D2 = distCoeffs2.clone();
    rms = cv::stereoCalibrate(objectPoints, imagePoints1, imagePoints2, K1, D1,
                              K2, D2, imageSize, R, T, E, F,
                              flags,  // 标定标志位
                              criteria);

    std::vector<double> all_errors;
    int index = 0;
    std::vector<cv::Vec3d> euler_angles;

    for (size_t i = 0; i < imagePoints1.size(); ++i)
    {
      const std::vector<cv::Point2f> &left_corners = imagePoints1[i];
      const std::vector<cv::Point2f> &right_corners = imagePoints2[i];
      const std::vector<cv::Point3f> &object_points = objectPoints[i];

      cv::Mat rvec1, tvec1;

      // 用左相机内参 (K1,D1) 把"世界点→左图像素"解成外参位姿 (rvec1,tvec1)
      // 即标定板在左相机坐标系下的位姿：X_L = R1·W + t1
      // rvec1 为 3 * 1 的向量，举例如下：
      // rvec = (0.1,
      //         0.2,
      //         0.3)

      // 第1步：模长 θ = √(0.1² + 0.2² + 0.3²)
      //               = √(0.01 + 0.04 + 0.09)
      //               = √0.14
      //               = 0.3742 rad  ≈ 21.44°      ← 旋转角

      // 第2步：方向 n = rvec / θ
      //               = (0.1/0.3742, 0.2/0.3742, 0.3/0.3742)
      //               = (0.2673, 0.5345, 0.8018)   ← 旋转轴（单位向量）
      // 验证一下它确实还是单位长度:0.2673² + 0.5345² + 0.8018² = 0.0714 +
      // 0.2857 + 0.6429 = 1.0 ✓

      // 所以这个 rvec 的意思是:
      // 绕斜轴 (0.267, 0.535, 0.802) 转 21.44°。
      cv::solvePnP(object_points, left_corners, K1, D1, rvec1, tvec1);

      cv::Mat R1, R2;

      // 旋转向量 rvec1 → 旋转矩阵 R1（后面做矩阵乘法要用矩阵，不用向量）
      cv::Rodrigues(rvec1, R1);

      // 把"标定板在左相机系的位姿"搬到右相机系，用双目标定求出的相对外参
      // (R,T)：
      //   旋转：R2 = R · R1
      //   平移：t2 = R · t1 + T
      R2 = R * R1;
      cv::Mat tvec2 = R * tvec1 + T;
      cv::Mat rvec2;

      // 再转回旋转向量 rvec2，因为下面的 projectPoints 接受的是
      // rvec（不是矩阵）
      cv::Rodrigues(R2, rvec2);

      // Collect pose euler angles
      cv::Vec3f angle = ConvertRotationMatrixToEulerAngles(R1);
      euler_angles.push_back(angle);

      std::vector<cv::Point2f> left_projected, right_projected;
      cv::projectPoints(object_points, rvec1, tvec1, K1, D1, left_projected);
      cv::projectPoints(object_points, rvec2, tvec2, K2, D2, right_projected);

      double left_error_sum = 0.0;
      for (size_t j = 0; j < left_corners.size(); ++j)
      {
        double dx = left_projected[j].x - left_corners[j].x;
        double dy = left_projected[j].y - left_corners[j].y;
        left_error_sum += dx * dx + dy * dy;
      }

      double right_error_sum = 0.0;
      for (size_t j = 0; j < right_corners.size(); ++j)
      {
        double dx = right_projected[j].x - right_corners[j].x;
        double dy = right_projected[j].y - right_corners[j].y;
        right_error_sum += dx * dx + dy * dy;
      }

      double total_error = left_error_sum + right_error_sum;
      double rms_error = sqrt(total_error / (2 * object_points.size()));

      std::cout << "Image " << index << ": rms_error = " << std::fixed
                << std::setprecision(4) << rms_error << std::endl;

      // all_errors.push_back(total_error);
      index++;
    }

    int status =
        JudgePoseRichness(euler_angles, pose_diversity_angle_threshold_);

    return status;
  }

  bool StereoCalibrator::ValidateParams(const cv::Mat &K1,
                                        const cv::Mat &K2,
                                        const cv::Mat &P1,
                                        const cv::Mat &T,
                                        const cv::Size &image_size)
  {
    bool is_params_ok = true;
    double half_width = image_size.width / 2.0;
    double half_height = image_size.height / 2.0;

    // Validate mono params
    if ((abs(K1.at<double>(0, 2) - half_width)) >= mono_cx_threhold_)
    {
      is_params_ok = false;
      std::printf("左目主点 cx 坐标偏移超过%f, 建议更换相机并重新标定\n",
                  mono_cx_threhold_);
    }

    if ((abs(K1.at<double>(1, 2) - half_height)) >= mono_cy_threhold_)
    {
      is_params_ok = false;
      std::printf("左目主点 cy 坐标偏移超过%f, 建议更换相机并重新标定\n",
                  mono_cy_threhold_);
    }

    if ((abs(K2.at<double>(0, 2) - half_width)) >= mono_cx_threhold_)
    {
      is_params_ok = false;
      std::printf("右目主点 cx 坐标偏移超过%f, 建议更换相机并重新标定\n",
                  mono_cx_threhold_);
    }

    if ((abs(K2.at<double>(1, 2) - half_height)) >= mono_cy_threhold_)
    {
      is_params_ok = false;
      std::printf("右目主点 cy 坐标偏移超过%f, 建议更换相机并重新标定\n",
                  mono_cy_threhold_);
    }

    // Validate stereo params
    std::printf("stereo_cx_th: %f, stereo_cy_th: %f\n", stereo_cx_threhold_,
                stereo_cy_threhold_);
    if ((abs(P1.at<double>(0, 2) - half_width)) >= stereo_cx_threhold_)
    {
      is_params_ok = false;
      std::printf("双目主点 cx 坐标偏移超过%f, 建议重新标定\n",
                  stereo_cx_threhold_);
    }

    if ((abs(P1.at<double>(1, 2) - half_height)) >= stereo_cy_threhold_)
    {
      is_params_ok = false;
      std::printf("双目主点 cy 坐标偏移超过%f, 建议重新标定\n",
                  stereo_cy_threhold_);
    }

    double baseline_signed = T.at<double>(0);
    double baseline_diff = abs(abs(baseline_signed) - baseline_ref_);
    if (baseline_diff > baseline_diff_threshold_)
    {
      is_params_ok = false;
      std::printf(
          "双目基线与参考值偏差过大, 建议重新标定。baseline = %.2f mm, "
          "与参考值 %.2f mm 相差 %.2f mm\n",
          abs(baseline_signed), baseline_ref_, baseline_diff);
    }

    if (baseline_signed > 0)
    {
      is_params_ok = false;
      std::printf("双目左右相机装反了,请检查相机。 baseline_signed: %f\n",
                  baseline_signed);
    }

    return is_params_ok;
  }
}  // namespace stereo_calib