// mono_calibrator/src/main.cpp
// 目标：单目相机内参标定（张正友法）——驱动 MonoCalibrator::CalibrateCamera。
//
// 输入：一批棋盘格图像目录 / 棋盘内角数 / 格子边长 / 畸变参数数
//       默认值与双目标定工程一致：宽11 高8 格子30.0mm 畸变8参数
// 输出：内参矩阵 K、畸变系数 D、重投影误差 RMS（打印 + 存 mono_cam.yml）
//
// 用法：
//   mono_calibrator [图像目录] [board_width] [board_height] [square_size mm]
//   [num_dist_params] 例：mono_calibrator
//   src/opencv_demo/mono_calibrator/test_images/left 11 8 30.0 8

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include <opencv2/opencv.hpp>

#include "mono_calibrator.h"

namespace fs = std::filesystem;

// 读目录下所有 png/jpg，按名字排序保证顺序稳定，返回图像数组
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
    if (!entry.is_regular_file())
    {
      continue;
    }

    std::string ext = entry.path().extension().string();
    if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
    {
      files.push_back(entry.path());
    }
  }
  std::sort(files.begin(), files.end());  // 让标定输入顺序稳定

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

  std::printf("读取到 %zu 张有效图像\n", images.size());
  return images;
}

int main(int argc, char **argv)
{
  // ── 参数：默认值与双目标定工程一致，逐个可被命令行覆盖 ──────
  fs::path image_dir = "src/opencv_demo/mono_calibrator/test_images/left";
  int board_width = 11;
  int board_height = 8;
  float square_size = 30.0f;  // mm
  int num_dist_params = 8;

  if (argc >= 2)
  {
    image_dir = argv[1];
  }

  if (argc >= 3)
  {
    board_width = std::stoi(argv[2]);
  }

  if (argc >= 4)
  {
    board_height = std::stoi(argv[3]);
  }

  if (argc >= 5)
  {
    square_size = std::stof(argv[4]);
  }

  if (argc >= 6)
  {
    num_dist_params = std::stoi(argv[5]);
  }

  std::printf("棋盘规格：内角 %d x %d，格子 %.1f mm\n", board_width,
              board_height, square_size);
  std::printf("畸变参数数：%d（5/8/14）\n", num_dist_params);

  // ── 输入：读图 ─────────────────────────────────────────────
  std::vector<cv::Mat> images = LoadImages(image_dir);
  if (images.empty())
  {
    std::printf("[ERROR] 没有可用的标定图像\n");
    return -1;
  }

  std::printf("图像尺寸：%d x %d\n", images[0].cols, images[0].rows);

  // ── 核心：单目标定（内参 K、畸变 D、误差 rms 由引用带回）───
  stereo_calib::MonoCalibrator calibrator;
  cv::Mat camera_matrix;  // 输出：内参矩阵 K
  cv::Mat dist_coeffs;    // 输出：畸变系数 D
  float rms = 0.0f;       // 输出：重投影误差

  int ret = calibrator.CalibrateCamera(images, board_width, board_height,
                                       square_size, num_dist_params,
                                       camera_matrix, dist_coeffs, rms);
  if (ret != 0)
  {
    std::printf("[ERROR] 标定失败，返回 %d\n", ret);
    return -1;
  }

  // ── 输出：打印 ──────────────────────────────────────
  std::printf("----------------------------------------\n");
  std::cout << "内参矩阵 K: " << camera_matrix << std::endl;
  std::cout << "畸变系数 D: " << dist_coeffs << std::endl;
  std::cout << "重投影误差 rms: " << rms << std::endl;
  std::printf("----------------------------------------\n");

  return 0;
}