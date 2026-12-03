// draw_points/main.cpp
// 目标：读取一张图像，用 PromptBox 把每一号位姿的期望棋盘摆放框
//       画到图上，按顺序保存到指定输出文件夹。
//
// 用法：
//   draw_points <输入图像路径> <输出文件夹>
//   例：draw_points test_images/lena.jpg out
//       → 输出 out/draw_box_00.png, out/draw_box_01.png, …
//
// 说明：
//   · DrawBox 的 index 是 0-based（内部查 index+1 对应的位姿），
//     超出范围返回 -1 → 正好当"遍历结束"信号，不用写死 pose 数量。
//   · 画框会直接改传入的 Mat，所以每号位姿都从 base 克隆一份再画。
//   · 输出文件夹不存在会自动创建。

#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>

#include <opencv2/opencv.hpp>

#include "prompt_box.h"

namespace fs = std::filesystem;

int main(int argc, char** argv)
{
  // ── 参数：输入图像 + 输出文件夹 ───────────────────────────
  if (argc < 3)
  {
    std::printf("用法: %s <输入图像路径> <输出文件夹>\n", argv[0]);
    return -1;
  }

  const std::string input_path = argv[1];
  const std::string out_dir = argv[2];
  cv::Mat base = cv::imread(input_path);
  if (base.empty())
  {
    std::printf("[ERROR] 无法读取图像: %s\n", input_path.c_str());
    return -1;
  }
  std::printf("输入图像: %s （%d x %d）\n", input_path.c_str(), base.cols,
              base.rows);

  // ── 建输出文件夹（已存在则忽略）───────────────────────────
  std::error_code ec;
  fs::create_directories(out_dir, ec);
  if (ec)
  {
    std::printf("[ERROR] 创建输出文件夹失败: %s — %s\n", out_dir.c_str(),
                ec.message().c_str());
    return -1;
  }

  stereo_calib::PromptBox prompt_box;

  // 想换成 Gemini 相机 / 校验位姿，改下面这两个枚举即可
  const auto camera_type = stereo_calib::CAMERA_SENSING;
  const auto picture_type = stereo_calib::CALIBRATION_TYPE;

  // ── 逐号位姿画框并保存，画完（返回非 0）自动停 ─────────────
  int saved = 0;
  for (int index = 0;; ++index)
  {
    cv::Mat canvas = base.clone();  // DrawBox 会改图，先克隆
    int ret = prompt_box.DrawBox(canvas, index, camera_type, picture_type);
    if (ret != 0) break;  // index 超出本组合的位姿数量

    // 输出路径 = 输出文件夹 / draw_box_%02d.png
    char file_name[64];
    std::snprintf(file_name, sizeof(file_name), "draw_box_%02d.png", index);
    const fs::path out_path = fs::path(out_dir) / file_name;

    if (!cv::imwrite(out_path.string(), canvas))
    {
      std::printf("[ERROR] 写文件失败: %s\n", out_path.c_str());
      break;
    }
    std::printf("#%02d  已保存 -> %s\n", index, out_path.c_str());
    ++saved;
  }

  std::printf("完成：共 %d 张画框图，位于 %s\n", saved, out_dir.c_str());
  return 0;
}