#pragma once
// 压缩时借用只读像素，解压时返回独立缓冲区。JPEG 数据可能包含零字节，std::string 在这里按长度保存二进制内容。

#include <string>
#include <vector>

namespace lan {
inline constexpr int FRAME_WIDTH = 1280;
inline constexpr int FRAME_HEIGHT = 720;
using Pixels = std::vector<unsigned char>;

std::string compressFrame(const Pixels& rgba, int width, int height);
Pixels expandFrame(const std::string& jpeg);
}  // namespace lan
