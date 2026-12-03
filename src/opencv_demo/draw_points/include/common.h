#pragma once

namespace stereo_calib
{
  /**
   * @brief 相机类型
   */
  enum CameraType
  {
    CAMERA_SENSING = 1,
    CAMERA_GEMINI = 2,
    CAMERA_GENERAL = 3,
    CAMERA_HAIKANG = 4,
  };

  /**
   * @brief 图像类型，区分标定图像还是校验图像
   */
  enum PictureType
  {
    CALIBRATION_TYPE = 1,
    VALIDATION_TYPE = 2,
  };

  struct PointUsingRatio
  {
    float uRatio;
    float vRatio;
  };

  struct ChessboardPose
  {
    int index;
    PointUsingRatio points[4];
  };

}  // namespace stereo_calib
