
#pragma once

#include <map>
#include <vector>

#include <opencv2/opencv.hpp>

#include "common.h"

namespace stereo_calib
{
  class PromptBox
  {
   public:
    PromptBox();

    int DrawBox(cv::Mat &input_image,
                int index,
                CameraType camera_type,
                PictureType picture_type);

   private:
    using ComboKey = std::pair<CameraType, PictureType>;
    std::map<ComboKey, std::vector<ChessboardPose>> comboPoses_;
  };

}  // namespace stereo_calib
