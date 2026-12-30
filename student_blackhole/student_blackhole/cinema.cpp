#include "cinema.hpp"

#include <algorithm>
#include <utility>

namespace {

constexpr Color blankColor{7, 11, 20, 255};

std::size_t areaOf(RasterSize size) {
    return static_cast<std::size_t>(size.width) * static_cast<std::size_t>(size.height);
}

} // namespace

Color rasterPixel(int x, int y, RasterSize size, const bh::Params& p, bool bending) {
    const double u = (2.0 * (x + 0.5) / size.width - 1.0) * 0.65;
    const double v = (1.0 - 2.0 * (y + 0.5) / size.height) * 0.39;
    const bh::Light light = bh::pixelLight(u, v, p, bending);
    return {bh::toChannel(light.r), bh::toChannel(light.g), bh::toChannel(light.b), 255};
}

bool exportPixels(const std::string& file, RasterSize size, const std::vector<Color>& pixels) {
    if (size.width <= 0 || size.height <= 0 || pixels.size() != areaOf(size)) {
        return false;
    }
    Image image{const_cast<Color*>(pixels.data()), size.width, size.height, 1,
        PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    return ExportImage(image, file.c_str());
}

bool exportStill(const std::string& file, const bh::Params& p, bool bending) {
    std::vector<Color> pixels;
    pixels.reserve(areaOf(exportSize));
    for (int y = 0; y < exportSize.height; ++y) {
        for (int x = 0; x < exportSize.width; ++x) {
            pixels.push_back(rasterPixel(x, y, exportSize, p, bending));
        }
    }
    return exportPixels(file, exportSize, pixels);
}

Cinema::~Cinema() {
    if (texture_.id != 0) {
        UnloadTexture(texture_);
    }
}

bool Cinema::resize(RasterSize size) {
    if (size.width <= 0 || size.height <= 0) {
        return false;
    }

    std::vector<Color> nextPixels(areaOf(size), blankColor);
    Image blank{nextPixels.data(), size.width, size.height, 1,
        PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    const Texture2D next = LoadTextureFromImage(blank);
    if (next.id == 0 || next.width != size.width || next.height != size.height) {
        if (next.id != 0) {
            UnloadTexture(next);
        }
        return false;
    }

    // 新纹理准备好以后再释放旧纹理。
    SetTextureFilter(next, TEXTURE_FILTER_BILINEAR);
    if (texture_.id != 0) {
        UnloadTexture(texture_);
    }
    texture_ = next;
    size_ = size;
    pixels_ = std::move(nextPixels);
    invalidate();
    return true;
}

void Cinema::invalidate() {
    row_ = 0;
    elapsedMs_ = 0.0;
    started_ = std::chrono::steady_clock::now();
    std::fill(pixels_.begin(), pixels_.end(), blankColor);
    if (validDimensions()) {
        UpdateTexture(texture_, pixels_.data());
    }
}

void Cinema::advance(const bh::Params& p, bool bending) {
    if (!validDimensions() || complete()) {
        return;
    }
    const int end = std::min(row_ + 4, size_.height);
    for (; row_ < end; ++row_) {
        const auto start = static_cast<std::size_t>(row_) * size_.width;
        for (int x = 0; x < size_.width; ++x) {
            pixels_[start + x] = rasterPixel(x, row_, size_, p, bending);
        }
    }
    UpdateTexture(texture_, pixels_.data());
    if (complete()) {
        elapsedMs_ = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - started_).count();
    }
}

void Cinema::draw(Rectangle area) const {
    if (!validDimensions()) {
        return;
    }
    const Rectangle source{0.0f, 0.0f, static_cast<float>(size_.width),
        static_cast<float>(size_.height)};
    DrawTexturePro(texture_, source, area, {0.0f, 0.0f}, 0.0f, WHITE);
}

bool Cinema::validDimensions() const {
    return texture_.id != 0 && texture_.width == size_.width && texture_.height == size_.height
        && pixels_.size() == areaOf(size_);
}
