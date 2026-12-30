#pragma once

#include "model.hpp"
#include "raylib.h"

#include <chrono>
#include <string>
#include <vector>

struct RasterSize {
    int width;
    int height;
};

inline constexpr RasterSize fullSize{240, 144};
inline constexpr RasterSize lowSize{120, 72};
inline constexpr RasterSize exportSize{480, 288};

Color rasterPixel(int x, int y, RasterSize size, const bh::Params& p, bool bending);
bool exportPixels(const std::string& file, RasterSize size, const std::vector<Color>& pixels);
bool exportStill(const std::string& file, const bh::Params& p, bool bending);

class Cinema {
public:
    Cinema() = default;
    ~Cinema();

    Cinema(const Cinema&) = delete;
    Cinema& operator=(const Cinema&) = delete;

    bool resize(RasterSize size);
    void invalidate();
    void advance(const bh::Params& p, bool bending);
    void draw(Rectangle area) const;

    RasterSize size() const { return size_; }
    int rows() const { return row_; }
    bool complete() const { return row_ == size_.height && size_.height > 0; }
    double milliseconds() const { return elapsedMs_; }
    bool validDimensions() const;
    const std::vector<Color>& pixels() const { return pixels_; }

private:
    RasterSize size_{};
    Texture2D texture_{};
    std::vector<Color> pixels_;
    int row_ = 0;
    double elapsedMs_ = 0.0;
    std::chrono::steady_clock::time_point started_{};
};
