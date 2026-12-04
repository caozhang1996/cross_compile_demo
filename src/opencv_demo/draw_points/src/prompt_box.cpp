#include "prompt_box.h"
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <stdexcept>

#include "common.h"
#include "corners_gemini.h"
#include "corners_sensing.h"

namespace stereo_calib
{
  // 用模板参数 N 承接数组长度：std::begin/end 需要它才能推出尾指针。
  // 若写成 const ChessboardPose (&arr)[]，长度信息丢失，编译期无法算 end。
  template <std::size_t N>
  std::vector<ChessboardPose> toVec(const ChessboardPose (&arr)[N])
  {
    return {std::begin(arr), std::end(arr)};
  }

  PromptBox::PromptBox()
  {
    comboPoses_.emplace(
        std::pair{CameraType::CAMERA_SENSING, PictureType::CALIBRATION_TYPE},
        toVec(kSensingCalibPoses));
    comboPoses_.emplace(
        std::pair{CameraType::CAMERA_SENSING, PictureType::VALIDATION_TYPE},
        toVec(kSensingValiPoses));
    comboPoses_.emplace(
        std::pair{CameraType::CAMERA_GEMINI, PictureType::CALIBRATION_TYPE},
        toVec(kGeminiCalibPoses));
    comboPoses_.emplace(
        std::pair{CameraType::CAMERA_GEMINI, PictureType::VALIDATION_TYPE},
        toVec(kGeminiValiPoses));
  }

  int PromptBox::DrawBox(cv::Mat &image,
                         int index,
                         CameraType camera_type,
                         PictureType picture_type)
  {
    ComboKey key = {camera_type, picture_type};
    auto it_key = comboPoses_.find(key);
    if (it_key == comboPoses_.end())
    {
      std::printf("[ERROR] wrong camera_type(%d) or picture_type(%d)\n",
                  static_cast<int>(camera_type),
                  static_cast<int>(picture_type));
      return -1;
    }
    std::vector<ChessboardPose> &poses = comboPoses_[key];

    if (poses.empty())
    {
      std::printf("[ERROR] No pose data\n");
      return -1;
    }

    // 查找目标位姿
    auto it = std::find_if(poses.begin(), poses.end(),
                           [index](const ChessboardPose &p) {
                             return p.index == (index + 1);
                           });  // index is 0-based
    if (it == poses.end())
    {
      std::printf("[ERROR] Invalid index: %d in picture_type(%d)\n", index,
                  static_cast<int>(picture_type));
      return -1;
    }

    const ChessboardPose &target_pose = *it;
    int h = image.rows, w = image.cols;

    // 计算缩放后的点
    std::vector<cv::Point> pts;
    for (const auto &p : target_pose.points)
    {
      pts.emplace_back(round(p.uRatio * w), round(p.vRatio * h));
    }

    /**
     * 绘制多条折线
     * img: 图像
     * pts: 顶点数组(多边形顶点的集合)
     * isClosed: 折线是否闭合
     * color: 折线颜色
     * thickness: 折线边缘的粗细
     * lineType: 线段类型,见 #LineTypes(LINE_8 / LINE_4 / LINE_AA 等)
     * shift: 顶点坐标的小数点位数(除以 2^shift 得到真实坐标)
     */
    cv::polylines(image, std::vector<std::vector<cv::Point>>{pts}, true,
                  cv::Scalar(0, 255, 0), 3);

    return 0;
  }
}  // namespace stereo_calib