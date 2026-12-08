// stereo_calibrator/src/main.cpp
// 目标：双目相机标定——读取左右目棋盘格图像对，驱动
//       StereoCalibrator::CalibrateStereo 完成全流程。
//
// CalibrateStereo 内部会依次做：
//   ① 单目标定左右目  → K1/D1、K2/D2（MonoCalibrator）
//   ② 双目标定        → R/T/E/F（cv::stereoCalibrate）
//   ③ 逐图 RMS 校验 + 姿态多样性校验
// 它只接收图像数组（棋盘参数 11×8、格子 30mm 均写死在头文件成员里），
// 标定结果在函数内部 printf，返回值 0=通过 / -1=失败。
// 本文件的职责：读图、喂给它、报告结果。
//
// 用法：
//   stereo_calibrator [test_images 路径]
//   只传一个根路径，函数内部自动拼接 left/ 和 right/ 两个子目录
//   例：stereo_calibrator \
//         src/opencv_demo/stereo_calibrator/test_images

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include <opencv2/opencv.hpp>

#include "stereo_calibrator.h"

namespace fs = std::filesystem;

// 读目录下所有 png/jpg，按文件名排序（保证 left/right 两目录的配对顺序一致）
static std::vector<cv::Mat> LoadImages(const fs::path &dir)
{
  std::vector<cv::Mat> images;
  if (!fs::exists(dir))
  {
    std::printf("[ERROR] 目录不存在: %s\n", dir.c_str());
    return images;
  }

  std::vector<fs::path> files;
  for (const auto &entry : fs::directory_iterator(dir))
  {
    if (!entry.is_regular_file()) continue;
    std::string ext = entry.path().extension().string();
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
    {
      files.push_back(entry.path());
    }
  }
  std::sort(files.begin(), files.end());  // 稳定排序，左右目录同名文件才对得上

  for (const auto &p : files)
  {
    cv::Mat img = cv::imread(p.string());
    if (img.empty())
    {
      std::printf("[WARN] 读取失败: %s\n", p.c_str());
      continue;
    }
    images.push_back(img);
  }
  std::printf("读取到 %zu 张\n", images.size());
  return images;
}

int main(int argc, char **argv)
{
  // ── 参数：只传一个 test_images 根路径，内部拼接 left/right 子目录 ──
  fs::path test_images_dir = "src/opencv_demo/stereo_calibrator/test_images";
  if (argc >= 2)
  {
    test_images_dir = argv[1];
  }

  fs::path left_dir = test_images_dir / "left";
  fs::path right_dir = test_images_dir / "right";

  // ── 读图 ───────────────────────────────────────────────────
  std::vector<cv::Mat> left_images = LoadImages(left_dir);
  std::vector<cv::Mat> right_images = LoadImages(right_dir);

  if (left_images.empty() || right_images.empty())
  {
    std::printf("[ERROR] 左右图像为空，无法标定\n");
    return -1;
  }

  if (left_images.size() != right_images.size())
  {
    std::printf("[ERROR] 左右图像数量不一致: %zu vs %zu\n", left_images.size(),
                right_images.size());
    return -1;
  }
  std::printf("图像对数量: %zu，尺寸 %d x %d\n", left_images.size(),
              left_images[0].cols, left_images[0].rows);

  // ── 核心：双目标定（内部自动做单目+双目全流程）─────────────
  stereo_calib::StereoCalibrator calibrator;
  int ret = calibrator.CalibrateStereo(left_images, right_images);

  // ── 结果 ───────────────────────────────────────────────────
  if (ret != 0)
  {
    std::printf(
        "[FAIL] 双目标定失败，返回 %d"
        "（可能 rms 超阈值或位姿多样性不足，看上面日志）\n",
        ret);
    return -1;
  }

  std::printf("[OK] 双目标定通过 ✓\n");
  return 0;
}