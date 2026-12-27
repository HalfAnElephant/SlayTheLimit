#pragma once

#include <string>
#include <vector>

namespace lan {
inline constexpr int FRAME_WIDTH = 1280;
inline constexpr int FRAME_HEIGHT = 720;
using Pixels = std::vector<unsigned char>;

std::string compressFrame(const Pixels& rgba, int width, int height);
Pixels expandFrame(const std::string& jpeg);
}  // namespace lan
