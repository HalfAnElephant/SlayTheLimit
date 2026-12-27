#include "network/FrameCodec.h"
#include "network/LanRoom.h"

#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <jpeglib.h>

namespace lan {
namespace {
// libjpeg 回调只拿到错误管理器指针，首成员放 manager 才能按这里的布局找回外层结构。调整顺序时必须同步检查 fail。
// 跳转目标按编解码调用分别保存，出错后回到对应的清理分支。longjmp 不提供常规的 C++ 异常展开语义。
struct ErrorHandler {
    jpeg_error_mgr manager;
    std::jmp_buf target;
};

void fail(j_common_ptr state) {
    std::longjmp(reinterpret_cast<ErrorHandler*>(state->err)->target, 1);
}
}  // namespace

std::string compressFrame(const Pixels& rgba, int width, int height) {
    if (width < 1 || height < 1 || width > 8192 || height > 8192 ||
        rgba.size() != static_cast<size_t>(width) * height * 4) return {};
    auto encoder = std::make_unique<jpeg_compress_struct>();
    ErrorHandler error{};
    encoder->err = jpeg_std_error(&error.manager);
    error.manager.error_exit = fail;
    auto output = std::make_unique<unsigned char*>(nullptr);
    unsigned long length = 0;
    if (setjmp(error.target)) {
        jpeg_destroy_compress(encoder.get());
        std::free(*output);
        return {};
    }
    jpeg_create_compress(encoder.get());
    jpeg_mem_dest(encoder.get(), output.get(), &length);
    encoder->image_width = FRAME_WIDTH;
    encoder->image_height = FRAME_HEIGHT;
    encoder->input_components = 3;
    encoder->in_color_space = JCS_RGB;
    jpeg_set_defaults(encoder.get());
    jpeg_set_quality(encoder.get(), 84, TRUE);
    jpeg_start_compress(encoder.get(), TRUE);
    unsigned char buffer[FRAME_WIDTH * 3];
    JSAMPROW row = buffer;
    while (encoder->next_scanline < FRAME_HEIGHT) {
        int y = encoder->next_scanline * height / FRAME_HEIGHT;
        for (int x = 0; x < FRAME_WIDTH; ++x) {
            int offset = (y * width + x * width / FRAME_WIDTH) * 4;
            for (int c = 0; c < 3; ++c) buffer[3 * x + c] = rgba[offset + c];
        }
        jpeg_write_scanlines(encoder.get(), &row, 1);
    }
    jpeg_finish_compress(encoder.get());
    jpeg_destroy_compress(encoder.get());
    std::string result;
    if (length <= LanRoom::MAX_FRAME) result.assign(reinterpret_cast<char*>(*output), length);
    std::free(*output);
    return result;
}

Pixels expandFrame(const std::string& jpeg) {
    if (jpeg.empty() || jpeg.size() > LanRoom::MAX_FRAME) return {};
    auto decoder = std::make_unique<jpeg_decompress_struct>();
    auto rgba = std::make_unique<Pixels>();
    ErrorHandler error{};
    decoder->err = jpeg_std_error(&error.manager);
    error.manager.error_exit = fail;
    if (setjmp(error.target)) {
        jpeg_destroy_decompress(decoder.get());
        return {};
    }
    jpeg_create_decompress(decoder.get());
    jpeg_mem_src(decoder.get(), reinterpret_cast<unsigned char*>(const_cast<char*>(jpeg.data())),
                 static_cast<unsigned long>(jpeg.size()));
    if (jpeg_read_header(decoder.get(), TRUE) != JPEG_HEADER_OK ||
        decoder->image_width != FRAME_WIDTH || decoder->image_height != FRAME_HEIGHT ||
        decoder->num_components != 3 || decoder->progressive_mode || decoder->arith_code ||
        decoder->data_precision != 8 || jpeg_has_multiple_scans(decoder.get())) {
        jpeg_destroy_decompress(decoder.get());
        return {};
    }
    decoder->out_color_space = JCS_RGB;
    jpeg_start_decompress(decoder.get());
    rgba->resize(FRAME_WIDTH * FRAME_HEIGHT * 4, 255);
    unsigned char buffer[FRAME_WIDTH * 3];
    JSAMPROW row = buffer;
    while (decoder->output_scanline < FRAME_HEIGHT) {
        auto target = rgba->data() + decoder->output_scanline * FRAME_WIDTH * 4;
        jpeg_read_scanlines(decoder.get(), &row, 1);
        for (int x = 0; x < FRAME_WIDTH; ++x)
            for (int c = 0; c < 3; ++c) target[4 * x + c] = buffer[3 * x + c];
    }
    jpeg_finish_decompress(decoder.get());
    jpeg_destroy_decompress(decoder.get());
    if (error.manager.num_warnings) return {};
    return std::move(*rgba);
}
}  // namespace lan
